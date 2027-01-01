#pragma once
/// @file
/// The translator's prompts and the clean-up of its answers: no llama.cpp here, so the unit tests need no model.
/// @ingroup plugin_llama
#include <string>
#include "rty/plugins/plugin_api.h"

namespace rty::llama {

/// How a model wants its prompt marked.
enum class Family {
    Gemma4,  ///< `<|turn>user ... <turn|>`: Gemma 4
    ChatML,  ///< `<|im_start|>user ... <|im_end|>`: EuroLLM, Qwen and many others
    HyMT,    ///< `<｜hy_User｜> ... <｜hy_Assistant｜>`: Tencent's Hy-MT translation models, with their own request
    Other,   ///< unknown: the model's own chat template, read from its file
};

/// The family of a model, from its file's name.
/// @param file_name The .gguf file's name, with or without its folder.
/// @return Gemma4 for "gemma-4", ChatML for "EuroLLM" or "Qwen", HyMT for "Hy-MT", else Other.
Family family_of(const std::string& file_name);
/// A language's English name, as the prompt says it.
/// @param code Its code ("de").
/// @return "German"; the code itself if it isn't known.
std::string language_name(const std::string& code);
/// What the user turn of the prompt says: the sentences before, then the request (as measured in #160; for Hy-MT the
/// request its makers recommend).
/// @param request The sentence and its context.
/// @param family The model's family.
/// @return The text, without the model's markers.
std::string user_message(const models::TranslationRequest& request, Family family = Family::Other);
/// The whole prompt for a family with its own markers.
/// @param family Gemma4, ChatML or HyMT.
/// @param user What user_message() made.
/// @return The prompt, ending where the model's answer begins.
std::string wrap(Family family, const std::string& user);
/// A model's answer without what isn't the translation: spaces around it, a label ("Translation:"), quotes around
/// it, and anything after a blank line.
/// @param answer The answer.
/// @return The translation.
std::string clean(const std::string& answer);

}  // namespace rty::llama
