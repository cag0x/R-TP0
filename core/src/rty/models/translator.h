#pragma once
/// @file
/// The interface of translator plugins: a sentence in one language in, the same sentence in another out (#87). Local
/// models and online services alike: a service that needs a sign-in or an API key says so through Translation::status.
#include <string>
#include <vector>

namespace rty::models {

/// @addtogroup plugin_api
/// @{

/// A sentence translated before, given as context: a language model reads it, others may ignore it.
struct Translated {
    std::string text;         ///< what was said, UTF-8
    std::string translation;  ///< what it became
};

/// One sentence to translate.
struct TranslationRequest {
    std::string text;                ///< the sentence, UTF-8, as the engine wrote it
    std::string source;              ///< its language ("tr", "ja"...), empty if unknown
    std::string target;              ///< the language it's wanted in ("en", "de"...)
    std::vector<Translated> before;  ///< the sentences before it and their translations, oldest first; may be empty
};

/// How a translation went.
enum class TranslationStatus {
    Ok,                  ///< text is the translation
    Failed,              ///< no translation this time (why says what happened); the next sentence may work
    NeedsAuthorization,  ///< the service needs a sign-in or an API key, or refused the one it has: nothing was sent
};

/// What a translator returns.
struct Translation {
    TranslationStatus status = TranslationStatus::Failed;  ///< how it went
    std::string text;                                      ///< the translation, UTF-8, when status is Ok
    std::string why;  ///< otherwise what went wrong, in plain words for the log and the user; "" when Ok
};

/// A translator plugin's object. Its calls come from one thread, never the audio or the UI thread, and may take long.
class Translator {
public:
    virtual ~Translator() = default;
    /// Loads a model from the plugin's catalog; called before any translate(). An online service gets "" and may
    /// check its sign-in or key here.
    /// @param model_path The model file, or "" if the plugin has no catalog.
    /// @return False if it can't be used; the reason is logged.
    virtual bool load(const std::wstring& model_path) = 0;
    /// Translates one sentence.
    /// @param request The sentence, its language, the wanted one and the sentences before it.
    /// @return The translation, or why there is none.
    virtual Translation translate(const TranslationRequest& request) = 0;
};

/// @}

}  // namespace rty::models
