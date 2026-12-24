/// @file
/// rty-llama.dll: language models for r-tp0-bench's second step (rty/bench/text_model.h), run by llama.cpp on the
/// graphics card through Vulkan. Not a plugin yet: the app doesn't load it, and it isn't shipped (issue #107).
/// @ingroup plugin_llama
#include <algorithm>
#include <chrono>
#include <string>
#include <vector>
#include "llama.h"
#include "rty/bench/text_model.h"
#include "rty/core/utf8.h"

namespace {

/// The prompt and the answer together, in tokens: enough for dozens of sentences. It takes graphics memory.
constexpr int CONTEXT_TOKENS = 4096;
constexpr int BATCH_TOKENS = 512;  ///< how many tokens of a prompt are read at once

/// llama.cpp's and ggml's log callback: warnings and errors as they are, the rest at debug.
/// @param level The piece's level.
/// @param text The piece, a line or a part of one.
/// @param user The logger.
void llama_log(ggml_log_level level, const char* text, void* user) {
    const auto& log = *static_cast<const rty::logging::Logger*>(user);
    std::string line = text;
    while (!line.empty() && line.back() == '\n') line.pop_back();
    if (line.empty() || line == ".") return;  // the dots of its progress bar
    if (level == GGML_LOG_LEVEL_ERROR)
        LOG_ERROR(log, "%s", line.c_str());
    else if (level == GGML_LOG_LEVEL_WARN)
        LOG_WARN(log, "%s", line.c_str());
    else
        LOG_DEBUG(log, "%s", line.c_str());
}

/// A model, its context, and the tokens the context holds.
class LlamaText : public rty::bench::TextModel {
public:
    /// Sends llama.cpp's log to the bench's.
    /// @param log The bench's logger.
    explicit LlamaText(const rty::logging::Logger& log) : log_("Llama", log) {
        llama_log_set(llama_log, &log_);
        llama_backend_init();
    }
    /// Frees the model and its graphics memory.
    ~LlamaText() override {
        unload();
        llama_backend_free();
        llama_log_set([](ggml_log_level, const char*, void*) {}, nullptr);
    }

    bool load(const std::wstring& path) override {
        unload();
        if (!__builtin_cpu_supports("avx2") || !__builtin_cpu_supports("fma")) {
            LOG_ERROR(log_, "this CPU lacks AVX2 or FMA, which the DLL is built for");
            return false;
        }
        auto params = llama_model_default_params();
        params.n_gpu_layers = -1;                 // all of them
        params.load_mode = LLAMA_LOAD_MODE_NONE;  // the file is closed after loading, not mapped: it's all on the card
        model_ = llama_model_load_from_file(rty::narrow(path).c_str(), params);
        if (!model_) return false;
        auto context = llama_context_default_params();
        context.n_ctx = CONTEXT_TOKENS;
        context.n_batch = BATCH_TOKENS;
        context_ = llama_init_from_model(model_, context);
        if (!context_) return unload(), false;
        // ggml compiles a shader when a prompt first needs it, by the prompt's length: seconds, for the first of a
        // size. So one of each size now, not while somebody waits for a sentence.
        std::string why;
        for (size_t count = 1; count <= BATCH_TOKENS; count *= 2)
            if (std::vector<llama_token> any(count, 1); !read(any.data(), count, why)) {
                LOG_ERROR(log_, "%s", why.c_str());
                return unload(), false;
            }
        llama_synchronize(context_);
        llama_memory_clear(llama_get_memory(context_), true);
        known_.clear();
        char about[128];
        llama_model_desc(model_, about, sizeof about);
        LOG_INFO(log_, "loaded %s: %s", rty::narrow(path).c_str(), about);
        return true;
    }

    bool answer(const std::string& prompt, int most_tokens, rty::bench::Answer& answer, std::string& why) override {
        if (!context_) return why = "no model is loaded", false;
        auto start = std::chrono::steady_clock::now();
        const llama_vocab* vocab = llama_model_get_vocab(model_);
        std::vector<llama_token> tokens(prompt.size() + 8);  // never more tokens than bytes, plus the model's own
        int n = llama_tokenize(vocab, prompt.data(), (int)prompt.size(), tokens.data(), (int)tokens.size(), true, true);
        if (n <= 0) return why = "the prompt can't be split into tokens", false;
        tokens.resize((size_t)n);
        if (n + most_tokens > CONTEXT_TOKENS)
            return why = "the prompt has " + std::to_string(n) + " tokens, too many with an answer of up to " +
                         std::to_string(most_tokens) + " in " + std::to_string(CONTEXT_TOKENS),
                   false;

        // What the last prompt began with too is still in the context: only the rest is read. The last token always,
        // because the answer's first one comes from reading it.
        size_t same = 0;
        while (same < known_.size() && same + 1 < tokens.size() && known_[same] == tokens[same]) ++same;
        if (!llama_memory_seq_rm(llama_get_memory(context_), 0, (llama_pos)same, -1)) {
            llama_memory_clear(llama_get_memory(context_), true);  // some models can't go back a part of the way
            same = 0;
        }
        known_.resize(same);
        for (size_t at = same; at < tokens.size(); at += BATCH_TOKENS)
            if (!read(tokens.data() + at, std::min(tokens.size() - at, (size_t)BATCH_TOKENS), why)) return false;

        answer = {};
        answer.prompt_tokens = n;
        answer.reused_tokens = (int)same;
        const float* scores;
        const int vocab_size = llama_vocab_n_tokens(vocab);
        for (;;) {
            if (!(scores = llama_get_logits_ith(context_, -1))) return why = "the model gave no scores", false;
            llama_token next = (llama_token)(std::max_element(scores, scores + vocab_size) - scores);
            if (llama_vocab_is_eog(vocab, next)) break;
            if ((answer.cut = answer.new_tokens == most_tokens)) break;
            ++answer.new_tokens;
            char piece[256];
            int length = llama_token_to_piece(vocab, next, piece, sizeof piece, 0, false);
            if (length > 0) answer.text.append(piece, (size_t)length);
            if (!read(&next, 1, why)) return false;
        }
        if (answer.cut) {  // maybe inside a character, which can be several tokens: drop its first bytes
            size_t start_of_last = answer.text.size();
            while (start_of_last && ((unsigned char)answer.text[start_of_last - 1] & 0xC0) == 0x80) --start_of_last;
            if (start_of_last) {
                unsigned char lead = (unsigned char)answer.text[--start_of_last];
                size_t length = lead < 0x80 ? 1 : lead < 0xE0 ? 2 : lead < 0xF0 ? 3 : 4;
                if (answer.text.size() - start_of_last < length) answer.text.resize(start_of_last);
            }
        }
        auto from = answer.text.find_first_not_of(" \n"), to = answer.text.find_last_not_of(" \n");
        answer.text = from == std::string::npos ? "" : answer.text.substr(from, to - from + 1);
        answer.ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        return true;
    }

private:
    /// Reads tokens into the context.
    /// @param tokens The tokens.
    /// @param count How many, at most BATCH_TOKENS.
    /// @param why Gets what's wrong, on failure.
    /// @return False if the model failed; the context is empty then.
    bool read(llama_token* tokens, size_t count, std::string& why) {
        if (int code = llama_decode(context_, llama_batch_get_one(tokens, (int)count))) {
            llama_memory_clear(llama_get_memory(context_), true);
            known_.clear();
            return why = "the model failed (llama_decode: " + std::to_string(code) + ")", false;
        }
        known_.insert(known_.end(), tokens, tokens + count);
        return true;
    }
    /// Frees the context and the model.
    void unload() {
        if (context_) llama_free(context_);
        if (model_) llama_model_free(model_);
        context_ = nullptr, model_ = nullptr;
        known_.clear();
    }

    rty::logging::Logger log_;          ///< [Llama][Bench]
    llama_model* model_ = nullptr;      ///< the model, in graphics memory
    llama_context* context_ = nullptr;  ///< its working memory
    std::vector<llama_token> known_;    ///< the tokens the context holds
};

}  // namespace

/// Makes a model object (rty::bench::TEXT_MODEL_CREATE).
/// @param log The bench's logger; must outlive the object.
/// @return It; free it with rty_text_model_destroy().
extern "C" [[gnu::dllexport]] rty::bench::TextModel* rty_text_model_create(const rty::logging::Logger& log) {
    return new LlamaText(log);
}
/// Frees a model object (rty::bench::TEXT_MODEL_DESTROY).
/// @param model The object.
extern "C" [[gnu::dllexport]] void rty_text_model_destroy(rty::bench::TextModel* model) { delete model; }
