#pragma once
/// @file
/// A language model run by llama.cpp on the graphics card through Vulkan: loads a .gguf file and answers prompts. The
/// translator plugin and r-tp0-bench's second step (rty-llama.dll) both use it.
/// @ingroup plugin_llama
#include <string>
#include <vector>
#include "rty/plugins/plugin_api.h"

struct llama_model;
struct llama_context;

namespace rty::llama {

/// What the model answered.
struct Answer {
    std::string text;       ///< without spaces and line breaks around it
    double ms = 0;          ///< from the prompt to the last token
    int prompt_tokens = 0;  ///< the prompt's length
    int reused_tokens = 0;  ///< how many of them were still known from the last prompt, so not read again
    int new_tokens = 0;     ///< the answer's length
    bool cut = false;       ///< whether it was still going on at the most tokens allowed
};

/// A model, its context, and the tokens the context holds. One thread at a time.
class Runner {
public:
    /// Sends llama.cpp's log to a logger.
    /// @param log The logger a "Llama" logger derives from; must outlive the runner.
    explicit Runner(const logging::Logger& log);
    /// Frees the model and its graphics memory.
    ~Runner();
    Runner(const Runner&) = delete;
    Runner& operator=(const Runner&) = delete;

    /// Loads a model, all of it on the graphics card.
    /// @param path The .gguf file.
    /// @return False if it can't be loaded; the reason is logged.
    bool load(const std::wstring& path);
    /// Answers a prompt, always with the likeliest token, so the same prompt gets the same answer.
    /// @param prompt The whole prompt, UTF-8, with the model's own markers. A marker in what somebody said would count
    ///        too: Whisper writes none.
    /// @param most_tokens Where to cut the answer.
    /// @param answer Gets the answer.
    /// @param why Gets what's wrong, on failure.
    /// @return False if no model is loaded, the prompt is too long or the model failed.
    bool answer(const std::string& prompt, int most_tokens, Answer& answer, std::string& why);
    /// A prompt with one user turn, marked by the model's own chat template (from its file).
    /// @param user What the user says.
    /// @return The prompt; "" if the model has no template llama.cpp knows.
    std::string chat(const std::string& user) const;

private:
    /// Reads tokens into the context.
    /// @param tokens The tokens.
    /// @param count How many, at most BATCH_TOKENS.
    /// @param why Gets what's wrong, on failure.
    /// @return False if the model failed; the context is empty then.
    bool read(int* tokens, size_t count, std::string& why);
    /// Frees the context and the model.
    void unload();

    logging::Logger log_;               ///< "Llama"
    llama_model* model_ = nullptr;      ///< the model, in graphics memory
    llama_context* context_ = nullptr;  ///< its working memory
    std::vector<int> known_;            ///< the tokens the context holds
};

}  // namespace rty::llama
