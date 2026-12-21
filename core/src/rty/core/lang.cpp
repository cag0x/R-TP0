/// @file
/// Implementation of rty/core/lang.h.
/// @ingroup core_text
#include "rty/core/lang.h"
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <memory>
#include <mutex>
#include "rty/core/settings.h"
#include "rty/core/utf8.h"

namespace rty::lang {

namespace {

/// One file's texts.
struct Layer {
    settings::Ini ini;  ///< the file
    bool english;       ///< in English, so its plurals are English ones
};

/// The texts in use. Never changed once made: set_language() makes another.
struct Table {
    std::string language = "en";  ///< its code; decides plurals and numbers
    std::vector<Layer> layers;    ///< where to look, in this order; the last is the built-in English
    bool lengthen = false;        ///< the language "long"
};

/// Windows' own ICU (icu.dll, Windows 10 1903 and later): the plural rules of every language.
struct Icu {
    void* (*open)(const char* locale, int type, int* error) = nullptr;  ///< uplrules_openForType
    /// uplrules_select
    int (*select)(const void* rules, double number, wchar_t* out, int capacity, int* error) = nullptr;
    void (*close)(void* rules) = nullptr;  ///< uplrules_close

    /// Loads it; without it, the functions stay nullptr.
    Icu() {
        HMODULE dll = LoadLibraryExW(L"icu.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!dll) return;
        open = (decltype(open))(void*)GetProcAddress(dll, "uplrules_openForType");
        select = (decltype(select))(void*)GetProcAddress(dll, "uplrules_select");
        close = (decltype(close))(void*)GetProcAddress(dll, "uplrules_close");
    }
};

/// The plural form a language uses for a number.
/// @param language Its code.
/// @param n The number.
/// @return "one", "few", "many", "other"...
std::string plural(const std::string& language, double n) {
    if (language != "en") {  // English needs no ICU, so a start in English doesn't load it
        static const Icu icu;
        int error = 0;  // above 0 is a failure, below a warning
        void* rules = icu.open && icu.select && icu.close ? icu.open(language.c_str(), 0, &error) : nullptr;
        wchar_t form[16] = L"";
        if (rules && error <= 0) icu.select(rules, n, form, (int)std::size(form), &error);
        if (rules) icu.close(rules);
        if (error <= 0 && *form) return narrow(form);
    }
    return std::abs(n) == 1 ? "one" : "other";
}

/// A number as a language writes it, whatever the user changed in Windows' own number format.
/// @param n The number.
/// @param language The language's code.
/// @return It, with the language's separators.
std::wstring format(const Number& n, const std::string& language) {
    std::wstring locale = widen(language);
    if (!IsValidLocaleName(locale.c_str())) locale = L"en";
    auto info = [&](LCTYPE type) {
        wchar_t s[16] = L"";
        GetLocaleInfoEx(locale.c_str(), type | LOCALE_NOUSEROVERRIDE, s, (int)std::size(s));
        return std::wstring(s);
    };
    std::wstring point = info(LOCALE_SDECIMAL), thousand = info(LOCALE_STHOUSAND), groups = info(LOCALE_SGROUPING);
    // "3;2;0" (12,34,567) is 32 for GetNumberFormat; without the 0 at the end the last group doesn't repeat: "3" is 30.
    groups.erase(std::remove(groups.begin(), groups.end(), L';'), groups.end());
    if (!groups.empty() && groups.back() == L'0')
        groups.pop_back();
    else
        groups += L'0';
    NUMBERFMTW f{(UINT)n.decimals,
                 1,
                 (UINT)_wtoi(groups.c_str()),
                 point.data(),
                 thousand.data(),
                 (UINT)_wtoi(info(LOCALE_INEGNUMBER).c_str())};
    char plain[400];  // the longest double has 309 digits
    snprintf(plain, sizeof plain, "%.*f", n.decimals, n.value);
    wchar_t out[800];
    return GetNumberFormatEx(locale.c_str(), 0, widen(plain).c_str(), &f, out, (int)std::size(out)) ? out
                                                                                                    : widen(plain);
}

/// Adds a built-in language's texts.
/// @param language Its code.
/// @param out Gets them, at the end; unchanged if there is no such language.
void add_builtin(const std::string& language, std::vector<Layer>& out) {
    for (auto& b : builtin()) {
        if (b.language != language) continue;
        Layer layer{{}, language == "en"};
        std::string why;
        layer.ini.parse(b.ini, why);  // can't fail: a unit test reads every built-in file
        out.push_back(std::move(layer));
    }
}

std::mutex s_mutex;                    ///< guards s_table
std::shared_ptr<const Table> s_table;  ///< the texts in use; nullptr until the first text: English

/// The texts in use now.
/// @return Them; they stay valid while another thread changes the language.
std::shared_ptr<const Table> table() {
    std::lock_guard<std::mutex> lock(s_mutex);
    if (!s_table) {
        auto english = std::make_shared<Table>();
        add_builtin("en", english->layers);
        s_table = english;
    }
    return s_table;
}

/// An entry, from the first file that has it.
/// @param t The texts.
/// @param id Its ID.
/// @param count The number that picks its plural form, or nullptr.
/// @param out Gets the entry.
/// @return False if no file has it.
bool find(const Table& t, const std::string& id, const double* count, std::string& out) {
    size_t dot = id.find('.');
    if (dot == std::string::npos) return false;
    std::string section = id.substr(0, dot), key = id.substr(dot + 1);
    for (auto& layer : t.layers) {
        if (count && (layer.ini.get(section, key + "." + plural(layer.english ? "en" : t.language, *count), out) ||
                      layer.ini.get(section, key + ".other", out)))
            return true;
        if (layer.ini.get(section, key, out)) return true;
    }
    return false;
}

/// A text in words.
/// @param t The texts.
/// @param id Its ID.
/// @param values What goes into its placeholders.
/// @return It, or the ID if there's no such entry.
std::wstring words(const Table& t, const std::string& id, const std::vector<Value>& values) {
    const double* count = nullptr;
    for (auto& v : values)
        if (auto* n = std::get_if<Number>(&v.value); n && v.name == "count") count = &n->value;
    std::string entry;
    if (!find(t, id, count, entry)) return widen(id);
    std::wstring in = widen(entry), out;
    if (t.lengthen) {
        size_t more = (in.size() * 2 + 4) / 5;                    // 40 %, rounded up
        for (size_t i = 0; i < more; ++i) in += L" long"[i % 5];  // short words, so that it wraps like a text
    }
    for (size_t at = 0; at < in.size();) {  // once from left to right: braces inside a value stay as they are
        size_t open = in.find(L'{', at), close = in.find(L'}', open);
        if (close == std::wstring::npos) return out + in.substr(at);
        out += in.substr(at, open - at);
        std::string name = narrow(in.substr(open + 1, close - open - 1));
        auto v = std::find_if(values.begin(), values.end(), [&](const Value& v) { return v.name == name; });
        if (v == values.end())
            out += in.substr(open, close + 1 - open);
        else if (auto* s = std::get_if<std::wstring>(&v->value))
            out += *s;
        else if (auto* n = std::get_if<Number>(&v->value))
            out += format(*n, t.language);
        else if (auto* inner = std::get_if<Text>(&v->value))
            out += words(t, inner->id, inner->values);
        at = close + 1;
    }
    return out;
}

}  // namespace

std::wstring text(const std::string& id, const std::vector<Value>& values) { return words(*table(), id, values); }

std::wstring text(const Text& t) { return text(t.id, t.values); }

bool set_language(const std::string& language, const std::wstring& file, std::string& why) {
    auto t = std::make_shared<Table>();
    t->lengthen = language == "long";
    std::string code = t->lengthen ? "en" : language;
    bool ok = true;
    if (!file.empty() && GetFileAttributesW(file.c_str()) != INVALID_FILE_ATTRIBUTES) {
        Layer layer{{}, code == "en"};
        ok = layer.ini.load(file, why);
        if (ok) t->layers.push_back(std::move(layer));
    }
    if (code != "en") add_builtin(code, t->layers);
    if (!t->layers.empty())
        t->language = code;
    else if (ok && code != "en")
        ok = false, why = "no texts for the language " + language;
    add_builtin("en", t->layers);
    std::lock_guard<std::mutex> lock(s_mutex);
    s_table = t;
    return ok;
}

}  // namespace rty::lang
