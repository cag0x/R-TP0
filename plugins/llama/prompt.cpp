/// @file
/// Implementation of prompt.h.
/// @ingroup plugin_llama
#include "prompt.h"
#include <algorithm>
#include <cctype>
#include <map>

namespace rty::llama {

Family family_of(const std::string& file_name) {
    std::string name = file_name;
    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return (char)std::tolower(c); });
    if (name.find("gemma-4") != std::string::npos) return Family::Gemma4;
    if (name.find("eurollm") != std::string::npos || name.find("qwen") != std::string::npos) return Family::ChatML;
    if (name.find("hy-mt") != std::string::npos) return Family::HyMT;
    return Family::Other;
}

std::string language_name(const std::string& code) {
    static const std::map<std::string, std::string> names = {
        {"ar", "Arabic"},  {"de", "German"},  {"en", "English"},   {"es", "Spanish"},
        {"fr", "French"},  {"hi", "Hindi"},   {"it", "Italian"},   {"ja", "Japanese"},
        {"ko", "Korean"},  {"nl", "Dutch"},   {"pl", "Polish"},    {"pt", "Portuguese"},
        {"ru", "Russian"}, {"tr", "Turkish"}, {"uk", "Ukrainian"}, {"zh", "Chinese"}};
    auto it = names.find(code);
    return it == names.end() ? code : it->second;
}

std::string user_message(const models::TranslationRequest& request, Family family) {
    std::string out;
    if (!request.before.empty()) {
        out += "Earlier sentences and their translations, only for context:\n";
        for (auto& b : request.before) out += b.text + " = " + b.translation + "\n";
        out += "\n";
    }
    std::string language = language_name(request.target);
    if (family == Family::HyMT)  // the model card's "Default Translation"
        return out + "Translate the following text into " + language +
               ". Note that you should only output the translated result without any additional explanation:\n\n" +
               request.text;
    return out + "Translate the following text into " + language + ". Answer with the " + language +
           " translation only.\n\n" + request.text;
}

std::string wrap(Family family, const std::string& user) {
    if (family == Family::Gemma4) return "<|turn>user\n" + user + "<turn|>\n<|turn>model\n";
    // the file's template; the tokenizer puts its begin-of-sentence token in front
    if (family == Family::HyMT)
        return "<\xEF\xBD\x9Chy_User\xEF\xBD\x9C>" + user + "<\xEF\xBD\x9Chy_Assistant\xEF\xBD\x9C>";
    return "<|im_start|>user\n" + user + "<|im_end|>\n<|im_start|>assistant";
}

std::string clean(const std::string& answer) {
    auto trim = [](std::string s) {
        size_t from = s.find_first_not_of(" \t\r\n"), to = s.find_last_not_of(" \t\r\n");
        return from == std::string::npos ? std::string() : s.substr(from, to - from + 1);
    };
    std::string s = trim(answer);
    if (size_t blank = s.find("\n\n"); blank != std::string::npos) s = trim(s.substr(0, blank));
    // "Translation:" or "English translation:" in front, as some models answer
    if (size_t colon = s.find(':'); colon != std::string::npos && colon < 40) {
        std::string label = s.substr(0, colon);
        std::transform(label.begin(), label.end(), label.begin(),
                       [](unsigned char c) { return (char)std::tolower(c); });
        if (label.size() >= 11 && label.compare(label.size() - 11, 11, "translation") == 0)
            s = trim(s.substr(colon + 1));
    }
    // Quotes around all of it: "...", “...”, «...»
    for (auto [open, close] :
         {std::pair<std::string, std::string>{"\"", "\""}, {"\xE2\x80\x9C", "\xE2\x80\x9D"}, {"\xC2\xAB", "\xC2\xBB"}})
        if (s.size() >= open.size() + close.size() && s.compare(0, open.size(), open) == 0 &&
            s.compare(s.size() - close.size(), close.size(), close) == 0 &&
            s.find(close, open.size()) == s.size() - close.size())
            s = trim(s.substr(open.size(), s.size() - open.size() - close.size()));
    return s;
}

}  // namespace rty::llama
