/// @file
/// Implementation of rty/app/setups.h.
#include "rty/app/setups.h"
#include <utility>
#include "rty/core/utf8.h"

namespace rty::app {

namespace {

/// The built-in setups, in the INI form of a user's file. The source is the Input page's "Default output" choice.
const char* const BUILTIN[][2] = {
    {"games", R"([setup]
name = Games and videos
description = Subtitles at the bottom of your screen
[input]
source = Default output (what you hear)
[outputs]
on-screen = true
vrchat-osc = false
transcriber = false
[listening]
post_ms = 1000
)"},
    {"vrchat", R"([setup]
name = VRChat
description = Subtitles on your screen and in your VRChat chatbox
[input]
source = Default output (what you hear)
[outputs]
on-screen = true
vrchat-osc = true
transcriber = false
[listening]
post_ms = 1000
)"},
    {"meetings", R"([setup]
name = Meetings and calls
description = Saves everything said to a file, no subtitles on screen
[input]
source = Default output (what you hear)
[outputs]
on-screen = false
vrchat-osc = false
transcriber = true
[listening]
post_ms = 1000
[transcriber]
recording = true
)"},
};

/// One value a setup sets: a setting (page, key) or, with page "outputs", an output on or off.
struct Value {
    std::string page;   ///< "input", "listening", "transcriber", or "outputs"
    std::string key;    ///< the setting, or the output's name
    std::string value;  ///< what it's set to; "true"/"false" for an output
    bool match = true;  ///< false: set, but not compared (it always starts off, as transcriber's Saving)
};

/// What a setup may set: the INI section (a settings page, or "outputs"), and its keys ("" for any).
const char* const ALLOWED[][2] = {
    {"input", "source"}, {"outputs", ""}, {"listening", ""}, {"transcriber", "recording"}};

/// A setup with its values, checked once.
struct Entry {
    Setup setup;                ///< what the menus show
    std::vector<Value> values;  ///< what it sets
};

SetupTarget g_target;          ///< set by init_setups()
std::vector<Entry> g_entries;  ///< the built-in setups, then the user's

/// A preset's values, only the ones a setup may set (ALLOWED).
/// @param p The preset.
/// @param dropped Gets "section.key" for each other key of those sections.
/// @return The setup and its values.
Entry entry(const presets::Preset& p, std::vector<std::string>& dropped) {
    Entry e{{p.id, p.name, ""}, {}};
    p.ini.get("setup", "description", e.setup.description);
    for (auto& [section, only] : ALLOWED)
        for (auto& [key, value] : p.ini.section(section)) {
            if (*only && key != only) {
                dropped.push_back(std::string(section) + "." + key);
                continue;
            }
            // Saving always starts off after a restart, so it can't tell which setup is in use.
            e.values.push_back({section, key, value, std::string(section) != "transcriber"});
        }
    return e;
}

/// Whether a value is in effect now.
/// @param v The value.
/// @return True if the setting has it, or the output is on or off as it says.
bool in_effect(const Value& v) {
    if (v.page == "outputs") return g_target.output_on(v.key) == (v.value == "true");
    std::string now;
    return g_target.get(v.page, v.key, now) && now == v.value;
}

}  // namespace

const std::vector<presets::Preset>& builtin_setups() {
    static const std::vector<presets::Preset> all = [] {
        std::vector<presets::Preset> out;
        for (auto& [id, text] : BUILTIN) {
            presets::Preset p;
            std::string why;
            presets::read(text, id, "setup", p, why);  // our own text: always valid (test_setups checks)
            out.push_back(std::move(p));
        }
        return out;
    }();
    return all;
}

void init_setups(SetupTarget target, const std::vector<std::wstring>& dirs, const logging::Logger& log) {
    g_target = std::move(target);
    g_entries.clear();
    std::vector<std::string> taken = {CUSTOM_SETUP}, dropped;
    for (auto& p : builtin_setups()) {
        taken.push_back(p.id);
        g_entries.push_back(entry(p, dropped));
    }
    for (auto& p : presets::load(dirs, "setup", taken, log)) {
        dropped.clear();
        g_entries.push_back(entry(p, dropped));
        for (auto& d : dropped)
            LOG_WARN(log, "setup %s: %s left out: a setup sets only the source, outputs and detection",
                     narrow(p.file).c_str(), d.c_str());
    }
}

std::vector<Setup> setups() {
    std::vector<Setup> out;
    for (auto& e : g_entries) out.push_back(e.setup);
    out.push_back({CUSTOM_SETUP, "My own settings", "Your own choice of sound, outputs and detection"});
    return out;
}

bool apply_setup(const std::string& id, std::string& why) {
    why.clear();
    if (id == CUSTOM_SETUP) return true;
    for (auto& e : g_entries) {
        if (e.setup.id != id) continue;
        for (auto& v : e.values) {
            std::string w;
            bool ok = v.page == "outputs" ? g_target.set_output(v.key, v.value == "true")
                                          : g_target.set(v.page, v.key, v.value, w);
            // An output that isn't installed only matters when the setup wants it on.
            if (!ok && !(v.page == "outputs" && v.value != "true"))
                why += (why.empty() ? "" : "; ") + v.page + " " + v.key + (w.empty() ? "" : ": " + w);
        }
        return why.empty();
    }
    why = "no setup named " + id;
    return false;
}

std::string current_setup() {
    for (auto& e : g_entries) {
        bool all = !e.values.empty();
        for (auto& v : e.values) all = all && (!v.match || in_effect(v));
        if (all) return e.setup.id;
    }
    return CUSTOM_SETUP;
}

std::vector<std::string> resume_setup() {
    std::vector<std::string> done;
    std::string id = current_setup();
    for (auto& e : g_entries) {
        if (e.setup.id != id) continue;
        for (auto& v : e.values) {
            std::string why;
            if (!v.match && !in_effect(v) && g_target.set(v.page, v.key, v.value, why))
                done.push_back(v.page + " " + v.key);
        }
    }
    return done;
}

void register_setup_commands(commands::Dispatcher& dispatcher) {
    using commands::Stage;
    // every ready-made setup: id, name, description; `*` the one in use
    dispatcher.add({"setups", "setups", Stage::Plugins, [](const std::string&) {
                        std::string out = "ok", current = current_setup();
                        for (auto& s : setups())
                            out += (out == "ok" ? " " : " | ") + std::string(s.id == current ? "*" : "") + s.id + " " +
                                   s.name + ": " + s.description;
                        return out;
                    }});
    // no argument: the one in use; `setup <id>` applies one (`tray menu setup:<id>` as the tray)
    dispatcher.add({"setup", "setup [<id>]", Stage::Plugins, [](const std::string& arg) {
                        if (arg.empty()) return "ok " + current_setup();
                        std::string why;
                        if (!apply_setup(arg, why)) return "err " + why;
                        return "ok " + current_setup();
                    }});
}

}  // namespace rty::app
