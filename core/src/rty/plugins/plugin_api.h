#pragma once
// What a plugin DLL and the app share. Plugins are built with this repo's toolchain (rty_add_plugin), so C++ types
// may cross the boundary; the magic, ABI version and compiler in Info make sure that's really the case.
// Rules for plugin code: no exception may leave a plugin function, and only the plugin frees what it made.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
#include "rty/core/logging.h"
#include "rty/core/utf8.h"  // rty::widen and rty::narrow (UTF-8 <-> UTF-16), header-only: for plugins too
#include "rty/models/engine.h"
#include "rty/outputs/output.h"

#define RTY_PLUGIN_MAGIC "RTYPLUG"

namespace rty::plugins {

// Bump whenever anything in this file, engine.h, output.h or logging.h's Logger/Backend changes shape.
constexpr uint32_t ABI_VERSION = 5;

enum class Kind : uint32_t { Engine = 1, Output = 2 };

// One setting on a plugin's page. The app draws a control for it and only ever hands the plugin valid values.
struct Field {
    enum class Type { Text, Int, Bool, Choice, Color, Hotkey };
    std::string key, label;
    Type type;
    std::string default_value;         // Bool: "true"/"false"; Color: "#RRGGBBAA"; Choice: one of choices;
                                       // Hotkey: "Ctrl+Alt+U" or "" (none), see core/hotkey.h
    int min = 0, max = 0;              // Int only
    std::vector<std::string> choices;  // Choice only
    bool advanced = false;             // technical: hidden until the page's "Show advanced settings" is ticked
};

// A plugin's settings page: the app shows it as its own tab in the debug window, drawn and themed like the app's.
struct SettingsPage {
    std::string title;  // the tab's name
    std::vector<Field> fields;
    // Called on the UI thread: once per field when the page is registered (with its value), then on every change.
    // Must return quickly.
    std::function<void(const std::string& key, const std::string& value)> on_change;
};

// What the app offers each plugin.
class Host {
public:
    virtual ~Host() = default;
    // The plugin's logger, tagged [plugin-name][Plugins][App]. Derive any other logger in the plugin from it.
    virtual const logging::Logger& log() const = 0;
    // Call from create(), at most once. on_change must stay valid until the plugin's object is destroyed.
    virtual void register_settings_page(const SettingsPage& page) = 0;

    // Settings of the plugin's own, kept in %APPDATA%\R-TP0\plugins\<name>\settings.ini, section
    // [settings], saved at once. The settings page's fields are kept there too, under their keys: the page shows
    // the saved values, and on_change gets them at startup. Changing a field's key here doesn't update the page.
    // Any thread.
    virtual std::string setting(const std::string& key, const std::string& fallback) const = 0;
    virtual void set_setting(const std::string& key, const std::string& value) = 0;
    // That folder, for any other files of the plugin's; made on the first call.
    virtual std::wstring data_dir() const = 0;

    // Debug marks on the audio's timeline, shown by tools/viewer when tracing (r-tp0-bench --trace); free otherwise.
    // ms counts from the start of the audio the app handed to the call in progress (an engine's process(): its
    // clip); the app places it in the stream. Tracks show as "<plugin>/<track>". Values plot as a series, events as
    // labelled ticks. Any thread, but only during a call from the app. tracing(): skip building marks when false.
    virtual bool tracing() const = 0;
    virtual void trace_value(const std::string& track, double ms, double value) = 0;
    virtual void trace_event(const std::string& track, double ms, const std::string& text) = 0;
};

// What rty_plugin_info() returns. The first three fields never move, so any version of the app can read them.
struct Info {
    char magic[8];         // RTY_PLUGIN_MAGIC
    uint32_t abi_version;  // ABI_VERSION when the plugin was built
    char compiler[128];    // __VERSION__ of the plugin's compiler
    Kind kind;
    const char* name;
    const char* version;
    const char* license;
    const models::ModelInfo* models;  // engine plugins: the model catalog
    size_t model_count;
    void* (*create)(Host& host);  // a new models::Engine* or outputs::Output*, by kind
    void (*destroy)(void* object);
};

using InfoFunction = const Info* (*)();
constexpr const char* INFO_EXPORT = "rty_plugin_info";

}  // namespace rty::plugins

// Every plugin defines these; rty_add_plugin() wires them into the plugin's Info.
void* rty_plugin_create(rty::plugins::Host& host);
void rty_plugin_destroy(void* object);
// Engine plugins also define their catalog.
extern const rty::models::ModelInfo rty_plugin_models[];
extern const size_t rty_plugin_model_count;
