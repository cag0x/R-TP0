#pragma once
/// @file
/// The texts the user sees, by ID, in the app's language (issue #132). English is core/lang/en.ini, built into the
/// program; @ref texts "Texts" tells how to add one.
/// @ingroup core_text
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace rty::lang {

/// @addtogroup core_text
/// @{

struct Value;

/// A text not yet put into words: its ID and values, so it can be shown again in another language.
struct Text {
    std::string id;             ///< its entry, "tray.quit": [tray] quit
    std::vector<Value> values;  ///< what goes into its {placeholders}
};

/// A number in a text, written as the language writes it: 1,234.5 or 1.234,5.
struct Number {
    double value;  ///< the number
    int decimals;  ///< digits after the decimal point
};

/// What replaces one {name} in a text.
struct Value {
    /// A name or other text that is the same in every language.
    /// @param name The placeholder's name.
    /// @param words The text.
    Value(std::string name, std::wstring words) : name(std::move(name)), value(std::move(words)) {}
    /// A whole number. One named "count" also picks the plural form.
    /// @param name The placeholder's name.
    /// @param number The number.
    Value(std::string name, long long number) : name(std::move(name)), value(Number{(double)number, 0}) {}
    /// A number with decimals.
    /// @param name The placeholder's name.
    /// @param number The number.
    /// @param decimals Digits after the decimal point.
    Value(std::string name, double number, int decimals) : name(std::move(name)), value(Number{number, decimals}) {}
    /// Another text, in the same language.
    /// @param name The placeholder's name.
    /// @param text The text.
    Value(std::string name, Text text) : name(std::move(name)), value(std::move(text)) {}

    std::string name;                                ///< the placeholder's name
    std::variant<std::wstring, Number, Text> value;  ///< what stands there
};

/// A text in the app's language; from English if the language lacks it. Any thread.
/// @param id Its entry, "tray.quit". With a value "count", the entry for that number: `<id>.one`, `<id>.other`...
/// @param values What replaces its {placeholders}; one without a value stays as it is.
/// @return The text, or the ID if there is no such entry.
std::wstring text(const std::string& id, const std::vector<Value>& values = {});

/// A Text in words.
/// @param t The text.
/// @return It, as text() with its ID and values gives it.
std::wstring text(const Text& t);

/// Changes the app's language. Texts already on screen stay as they are. Any thread.
/// @param language Its code ("en", "pt-BR"), or "long": English, every entry 40 % longer, to test layouts.
/// @param file More texts for it, which win over the built-in ones; a missing file is fine, "" is none.
/// @param why What went wrong, on failure.
/// @return False if the file can't be read (the built-in texts are used) or there are no texts for the language
/// (English is used).
bool set_language(const std::string& language, const std::wstring& file, std::string& why);

/// A language file built into the program.
struct Builtin {
    const char* language;  ///< its code, the file's name
    const char* ini;       ///< the file's text
};

/// The files in core/lang (generated, cmake/lang.cpp.in).
/// @return Them.
const std::vector<Builtin>& builtin();

/// @}

}  // namespace rty::lang
