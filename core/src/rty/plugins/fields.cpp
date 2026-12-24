/// @file
/// Implementation of rty/plugins/fields.h.
/// @ingroup host
#include "rty/plugins/fields.h"
#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <set>
#include "rty/core/color.h"
#include "rty/core/hotkey.h"
#include "rty/core/settings.h"

namespace rty::plugins {

bool check_value(const Field& field, const std::string& value, std::string& out, std::string& why) {
    switch (field.type) {
    case Field::Type::Text:
    case Field::Type::Folder:
    case Field::Type::File:
        if (value.find_first_of("\r\n") != std::string::npos) return why = "must be one line", false;
        out = value;
        return true;
    case Field::Type::Int: {
        bool digits = !value.empty() && std::all_of(value.begin() + (value[0] == '-'), value.end(),
                                                    [](char c) { return c >= '0' && c <= '9'; });
        errno = 0;
        long v = digits && value != "-" ? std::strtol(value.c_str(), nullptr, 10) : 0;
        if (!digits || value == "-" || errno == ERANGE || v < field.min || v > field.max)
            return why =
                       "must be a whole number from " + std::to_string(field.min) + " to " + std::to_string(field.max),
                   false;
        out = std::to_string(v);
        if (!field.choices.empty() &&
            std::find(field.choices.begin(), field.choices.end(), out) == field.choices.end()) {
            why = "must be one of:";
            for (auto& c : field.choices) why += " " + c;
            return false;
        }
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
    case Field::Type::Hotkey: {
        hotkey::Combo c;
        if (!hotkey::parse(value, c, why)) return false;
        out = hotkey::format(c);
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
        if (!settings::valid_key(f.key) || f.key.find(' ') != std::string::npos)
            return why = "field \"" + f.label +
                         "\" needs a key without spaces, = : or line breaks, not starting with [ ; #",
                   false;
        if (!keys.insert(f.key).second) return why = "two fields have the key " + f.key, false;
        if (f.type == Field::Type::Int && f.min > f.max) return why = f.key + ": min is above max", false;
        if (f.type == Field::Type::Choice && f.choices.empty()) return why = f.key + ": no choices", false;
        if (!f.choice_labels.empty() && f.choice_labels.size() != f.choices.size())
            return why = f.key + ": choice_labels must match choices one to one", false;
        if (!f.depends_on.empty()) {
            auto on = std::find_if(page.fields.begin(), page.fields.end(),
                                   [&](const Field& g) { return g.key == f.depends_on; });
            if (on == page.fields.end() || &*on >= &f || on->type != Field::Type::Bool)
                return why = f.key + ": depends_on must name a Bool field above it", false;
            // The page builds normal fields before advanced ones, each kind group by group in the order the groups
            // first come, and Home's (primary) not at all: a field is nested only under a Bool built before it (#217).
            auto group_at = [&](const Field& x) {
                return std::find_if(page.fields.begin(), page.fields.end(),
                                    [&](const Field& g) {
                                        return !g.primary && g.advanced == x.advanced && g.group == x.group;
                                    }) -
                       page.fields.begin();
            };
            if (!f.primary && (on->primary || on->advanced > f.advanced ||
                               (on->advanced == f.advanced && group_at(*on) > group_at(f))))
                return why = f.key + ": depends_on must name a Bool the page shows before it", false;  // not shown
        }
        std::string out, bad;
        for (auto& c : f.type == Field::Type::Int ? f.choices : std::vector<std::string>{})
            if (!check_value(Field{f.key, f.label, f.type, c, f.min, f.max}, c, out, bad) || out != c)
                return why = f.key + ": choice " + c + " " + (bad.empty() ? "must be written as " + out : bad), false;
        if (!check_value(f, f.default_value, out, bad)) return why = f.key + ": default " + bad, false;
    }
    return true;
}

SettingsPage persisted(const SettingsPage& page, settings::Store& store, const std::string& section,
                       const logging::Logger& log, std::vector<std::string> skip) {
    SettingsPage out = page;
    auto skipped = [skip](const std::string& key) { return std::find(skip.begin(), skip.end(), key) != skip.end(); };
    for (auto& f : out.fields) {
        if (skipped(f.key) || !store.has(section, f.key)) continue;
        std::string saved = store.get(section, f.key, ""), value, why;
        if (check_value(f, saved, value, why))
            f.default_value = value;
        else
            LOG_WARN(log, "saved %s.%s \"%s\" ignored: %s", section.c_str(), f.key.c_str(), saved.c_str(), why.c_str());
    }
    out.on_change = [inner = page.on_change, &store, section, skipped](const std::string& key,
                                                                       const std::string& value) {
        if (!skipped(key)) store.set(section, key, value);
        if (inner) inner(key, value);
    };
    return out;
}

}  // namespace rty::plugins
