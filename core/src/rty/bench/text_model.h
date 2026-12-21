#pragma once
/// @file
/// The bench's second step, text in and text out: the interface between r-tp0-bench and rty-llama.dll
/// (plugins/llama). Not part of the plugin interface: only the bench loads that DLL, and both come from one build.
#include <string>
#include "rty/core/logging.h"

namespace rty::bench {

/// @addtogroup bench
/// @{

/// What a text model answered.
struct Answer {
    std::string text;       ///< without spaces and line breaks around it
    double ms = 0;          ///< from the prompt to the last token
    int prompt_tokens = 0;  ///< the prompt's length
    int reused_tokens = 0;  ///< how many of them were still known from the last prompt, so not read again
    int new_tokens = 0;     ///< the answer's length
    bool cut = false;       ///< whether it was still going on at the most tokens allowed
};

/// A language model.
class TextModel {
public:
    virtual ~TextModel() = default;
    /// Loads a model.
    /// @param path The .gguf file.
    /// @return False if it can't be loaded; the reason is logged.
    virtual bool load(const std::wstring& path) = 0;
    /// Answers a prompt, always with the likeliest token, so the same prompt gets the same answer.
    /// @param prompt The whole prompt, UTF-8, with the model's own markers (`<|im_start|>`). A marker in what somebody
    ///               said would count too: Whisper writes none.
    /// @param most_tokens Where to cut the answer.
    /// @param answer Gets the answer.
    /// @param why Gets what's wrong, on failure.
    /// @return False if the prompt is too long or the model failed.
    virtual bool answer(const std::string& prompt, int most_tokens, Answer& answer, std::string& why) = 0;
};

/// An export of rty-llama.dll: makes a TextModel, to be freed with rty_text_model_destroy.
constexpr const char* TEXT_MODEL_CREATE = "rty_text_model_create";
/// Its type: takes the logger to use, which must outlive the model.
using TextModelCreate = TextModel* (*)(const logging::Logger&);
/// rty-llama.dll's other export: frees a TextModel, in the DLL that made it.
constexpr const char* TEXT_MODEL_DESTROY = "rty_text_model_destroy";
/// Its type.
using TextModelDestroy = void (*)(TextModel*);

/// @}

}  // namespace rty::bench
