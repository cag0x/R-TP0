#include "plugins/fields.h"
#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <set>
#include "core/color.h"

namespace rty::plugins {

bool check_value(const Field& field, const std::string& value, std::string& out, std::string& why) {
    switch (field.type) {
    case Field::Type::Text:
        if (value.find_first_of("\r\n") != std::string::npos) return why = "must be one line", false;
        out = value;
        return true;
    case Field::Type::Int: {
        bool digits = !value.empty() && std::all_of(value.begin() + (value[0] == '-'), value.end(),
                                                    [](char c) { return c >= '0' && c <= '9'; });
        errno = 0;
        long v = digits && value != "-" ? std::strtol(value.c_str(), nullptr, 10) : 0;
        if (!digits || value == "-" || errno == ERANGE || v < field.min || v > field.max)
            return why = "must be a whole number from " + std::to_string(field.min) + " to " +
                         std::to_string(field.max), false;
        out = std::to_string(v);
        return true;
    }
    case Field::Type::Bool:
        if (value != "true" && value != "false") return why = "must be true or false", false;
        out = value;
        return true;
    case Field::Type::Choice:
        if (std::find(field.choices.begin(), field.choices.end(), value) == field.choices.end()) {
            why = "must be one of:";
            for (auto& c : field.choices) why += " " + c;
            return false;
        }
        out = value;
        return true;
    case Field::Type::Color: {
        color::Rgba c;
        if (!color::parse(value, c)) return why = "must be a color as #RRGGBB or #RRGGBBAA", false;
        out = color::format(c);
        return true;
    }
    }
    return why = "unknown field type", false;
}

bool check_page(const SettingsPage& page, std::string& why) {
    if (page.title.empty()) return why = "the page has no title", false;
    if (!page.on_change) return why = "the page has no on_change", false;
    std::set<std::string> keys;
    for (auto& f : page.fields) {
        if (f.key.empty() || f.key.find(' ') != std::string::npos)
            return why = "field \"" + f.label + "\" needs a key without spaces", false;
        if (!keys.insert(f.key).second) return why = "two fields have the key " + f.key, false;
        if (f.type == Field::Type::Int && f.min > f.max) return why = f.key + ": min is above max", false;
        if (f.type == Field::Type::Choice && f.choices.empty()) return why = f.key + ": no choices", false;
        std::string out, bad;
        if (!check_value(f, f.default_value, out, bad)) return why = f.key + ": default " + bad, false;
    }
    return true;
}

}  // namespace rty::plugins
