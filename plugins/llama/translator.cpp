/// @file
/// The llama translator plugin (#87): a language model on the graphics card translates each settled sentence, with
/// the sentences before it as context. Its catalog holds the two models chosen in #160.
/// @ingroup plugin_llama
#include <filesystem>
#include "prompt.h"
#include "runner.h"

namespace {

using rty::models::Translation;
using rty::models::TranslationStatus;

/// Longest answer: a sentence of speech is far shorter.
constexpr int MOST_TOKENS = 256;

/// A rty::models::Translator over a Runner.
class LlamaTranslator : public rty::models::Translator {
public:
    /// @param host The app.
    explicit LlamaTranslator(rty::plugins::Host& host) : log_(host.log()), runner_(log_) {}

    bool load(const std::wstring& model_path) override {
        if (model_path.empty()) {
            LOG_ERROR(log_, "no model to load: pick one of the catalog's");
            return false;
        }
        family_ = rty::llama::family_of(rty::narrow(std::filesystem::path(model_path).filename()));
        return runner_.load(model_path);
    }

    Translation translate(const rty::models::TranslationRequest& request) override {
        std::string user = rty::llama::user_message(request, family_);
        std::string prompt =
            family_ == rty::llama::Family::Other ? runner_.chat(user) : rty::llama::wrap(family_, user);
        if (prompt.empty()) prompt = rty::llama::wrap(rty::llama::Family::ChatML, user);  // no template it knows
        rty::llama::Answer answer;
        std::string why;
        if (!runner_.answer(prompt, MOST_TOKENS, answer, why)) return {TranslationStatus::Failed, "", why};
        std::string text = rty::llama::clean(answer.text);
        if (text.empty()) return {TranslationStatus::Failed, "", "the model gave no translation"};
        LOG_DEBUG(log_, "%.0f ms, %d tokens (%d reused), %d new%s", answer.ms, answer.prompt_tokens,
                  answer.reused_tokens, answer.new_tokens, answer.cut ? ", cut" : "");
        return {TranslationStatus::Ok, text, ""};
    }

private:
    rty::logging::Logger log_;                               ///< the plugin's
    rty::llama::Runner runner_;                              ///< the model
    rty::llama::Family family_ = rty::llama::Family::Other;  ///< how its prompts are marked
};

}  // namespace

// The two sizes chosen in #160, pinned to the files measured there (revision and SHA-256), named with the model's
// maker and who made the file, as their Apache-2.0 licenses ask (#107).
const rty::models::ModelInfo rty_plugin_models[] = {
    {"gemma-4-E2B-it-Q4_K_M",
     "https://huggingface.co/unsloth/gemma-4-E2B-it-GGUF/resolve/0314792d7f1f7e229411f620751375812bb9faf2/"
     "gemma-4-E2B-it-Q4_K_M.gguf",
     "740185b21d22ceb83a11c3aa62ad5842ef32c70f6096d756bbee85a1e4ec34b8", "Apache-2.0", 3106738272ull, 2100ull << 20,
     "Translation", "Gemma 4 E2B by Google, file by Unsloth. Fits beside a game on most graphics cards", true},
    {"EuroLLM-9B-Instruct-Q4_K_M",
     "https://huggingface.co/bartowski/EuroLLM-9B-Instruct-GGUF/resolve/55e5590cc457e42ed197c34c5b10403472b05d54/"
     "EuroLLM-9B-Instruct-Q4_K_M.gguf",
     "785a3b2883532381704ef74f866f822f179a931801d1ed1cf12e6deeb838806b", "Apache-2.0", 5582838496ull, 6200ull << 20,
     "Better translation", "EuroLLM-9B by the EuroLLM team, file by bartowski. For large graphics cards", false},
};
const size_t rty_plugin_model_count = 2;

void* rty_plugin_create(rty::plugins::Host& host) {
    return static_cast<rty::models::Translator*>(new LlamaTranslator(host));
}
void rty_plugin_destroy(void* object) { delete static_cast<rty::models::Translator*>(object); }
