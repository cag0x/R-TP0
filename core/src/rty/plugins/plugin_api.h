#pragma once
/// @file
/// What a plugin DLL and the app share. Plugins are built with this repo's toolchain (rty_add_plugin), so C++ types
/// may cross the boundary; the magic, ABI version and compiler in Info make sure that's really the case.
/// Rules for plugin code: no exception may leave a plugin function, and only the plugin frees what it made.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
#include "rty/core/logging.h"
#include "rty/core/speech.h"
#include "rty/models/translator.h"
#include "rty/core/utf8.h"  // rty::widen and rty::narrow (UTF-8 <-> UTF-16), header-only: for plugins too
#include "rty/models/engine.h"
#include "rty/outputs/output.h"

/// The first bytes of every plugin's Info: tells a plugin DLL from any other DLL.
#define RTY_PLUGIN_MAGIC "RTYPLUG"

namespace rty::plugins {

/// @addtogroup plugin_api
/// @{

/// Bump whenever anything in this file, engine.h, output.h, speech.h, translator.h or logging.h's Logger/Backend
/// changes shape.
constexpr uint32_t ABI_VERSION = 9;

/// What a plugin makes: the object its create() returns.
enum class Kind : uint32_t {
    Engine = 1,      ///< a models::Engine: audio in, text out
    Output = 2,      ///< an outputs::Output: results in, shown or sent somewhere
    Detector = 3,    ///< an audio::Detector: audio in, where the speech is out
    Denoiser = 4,    ///< an audio::Denoiser: audio in, cleaner audio out
    Translator = 5,  ///< a models::Translator: a sentence in, the same in another language out
};

/// A kind's name, as logs and IPC show it.
/// @param kind The kind.
/// @return "engine", "output", "detector", "denoiser" or "translator"; "unknown" for anything else.
inline const char* kind_name(Kind kind) {
    switch (kind) {
    case Kind::Engine:
        return "engine";
    case Kind::Output:
        return "output";
    case Kind::Detector:
        return "detector";
    case Kind::Denoiser:
        return "denoiser";
    case Kind::Translator:
        return "translator";
    }
    return "unknown";
}

/// One setting on a plugin's page. The app draws a control for it and only ever hands the plugin valid values.
struct Field {
    /// The kind of control, and so the values the field can have.
    enum class Type {
        Text,    ///< any UTF-8 text
        Int,     ///< a whole number from min to max
        Bool,    ///< a check box: "true" or "false"
        Choice,  ///< a drop-down: one of choices
        Color,   ///< a color button: "#RRGGBBAA"
        Hotkey,  ///< a global shortcut: "Ctrl+Alt+U", or "" for none
        Folder,  ///< a folder's full path, picked with Open and Change
        File,    ///< a file's full path, or "" for none, picked with Choose file (see filter)
    };
    /// How an Int is drawn on a normal page (advanced Ints are always a number box with their unit).
    enum class Style {
        Number,  ///< a number box
        Slider,  ///< a slider, its value at the right (with its unit or choice label)
    };
    std::string key;                   ///< the setting's name in settings.ini, and in on_change
    std::string label;                 ///< what the page shows next to the control
    Type type;                         ///< the control
    std::string default_value;         ///< Bool: "true"/"false"; Color: "#RRGGBBAA"; Choice: one of choices;
                                       ///< Hotkey: "Ctrl+Alt+U" or "" (none), see core/hotkey.h
    int min = 0;                       ///< Int only: the smallest value
    int max = 0;                       ///< Int only: the largest value
    std::vector<std::string> choices;  ///< Choice: the values; Int: if any, the only values, shown as a drop-down
    bool advanced = false;             ///< technical: hidden until the page's "Show advanced settings" is ticked
    /// One sentence in plain words under the label: what it does, and what changes if you change it.
    std::string description;
    std::string group;  ///< the heading it sits under; "" for the page's first group, which has none
    /// Choice and Int with choices: what each value shows as, by position ("日本語 · Japanese" for "ja");
    /// empty: the values as they are.
    std::vector<std::string> choice_labels;
    std::string unit;             ///< Int: shown after the number ("ms", "MB", "%"), never in the label
    Style style = Style::Number;  ///< Int: number box or slider
    /// The key of a Bool field above this one on the page: this field shows nested under it while it's on. The Bool
    /// must come first on the page: not on Home (primary), not advanced unless this one is, and in this field's group
    /// or one that comes before it.
    std::string depends_on;
    /// Engine fields: shown on Home's Languages group instead of the engine's own page (whisper: language,
    /// translate).
    bool primary = false;
    /// File: the file types offered, as "Name|*.ext;*.ext2" ("Jinja template|*.jinja;*.txt"); "" for any file.
    std::string filter;
};

/// A plugin's settings page: the app shows it as a page of its own in the settings window, drawn and themed like
/// the app's.
struct SettingsPage {
    std::string title;          ///< the page's name
    std::vector<Field> fields;  ///< the controls, top to bottom
    /// Called on the UI thread: once per field when the page is registered (with its value), then on every change.
    /// Must return quickly.
    std::function<void(const std::string& key, const std::string& value)> on_change;
    std::string description;  ///< a line under the page's title, or "" for none
};

/// The subtitle's text settings (Subtitle page), so an output can show what the subtitle shows: keep its text in an
/// outputs::SubtitleText, and drop the oldest sentence after linger_ms without new text, as OnScreenOutput::tick()
/// does.
struct Subtitle {
    int sentences;  ///< the newest whole sentences shown
    int linger_ms;  ///< with no new text, the oldest sentence goes after this; 0: never
};

/// What the app offers each plugin.
class Host {
public:
    virtual ~Host() = default;
    /// The plugin's logger, tagged [plugin-name][Plugins][App]. Derive any other logger in the plugin from it.
    /// @return The logger, valid for the plugin's lifetime.
    virtual const logging::Logger& log() const = 0;
    /// Shows the plugin's settings page. Call from create(), at most once.
    /// @param page The page; its on_change must stay valid until the plugin's object is destroyed.
    virtual void register_settings_page(const SettingsPage& page) = 0;

    /// A setting of the plugin's own, kept in `%APPDATA%\R-TP0\plugins\<name>\settings.ini`, section [settings],
    /// saved at once. The settings page's fields are kept there too, under their keys: the page shows the saved
    /// values, and on_change gets them at startup. Changing a field's key here doesn't update the page. Any thread.
    /// @param key The setting's name.
    /// @param fallback What to return if it isn't set.
    /// @return The saved value, or fallback.
    virtual std::string setting(const std::string& key, const std::string& fallback) const = 0;
    /// Saves a setting of the plugin's own at once (see setting()). Any thread.
    /// @param key The setting's name.
    /// @param value Its new value.
    virtual void set_setting(const std::string& key, const std::string& value) = 0;
    /// The folder of the plugin's settings.ini, for any other files of the plugin's; made on the first call.
    /// @return Its full path.
    virtual std::wstring data_dir() const = 0;
    /// The subtitle's current text settings. UI thread only (Output::on_result() runs there).
    /// @return The settings.
    virtual Subtitle subtitle() const = 0;

    /// Whether debug marks are being recorded: tools/viewer shows them when tracing (r-tp0-bench --trace). Skip
    /// building marks when false; trace_value() and trace_event() cost nothing then anyway.
    /// @return True while tracing.
    virtual bool tracing() const = 0;
    /// Puts a value on the audio's timeline; a track's values plot as a series, shown as `<plugin>/<track>`. Any
    /// thread, but only during a call from the app.
    /// @param track The series' name.
    /// @param ms When, from the start of the audio the app handed to the call in progress (an engine's process(): its
    ///        clip); the app places it in the stream.
    /// @param value The value.
    virtual void trace_value(const std::string& track, double ms, double value) = 0;
    /// Puts a labelled tick on the audio's timeline, like trace_value().
    /// @param track The track's name.
    /// @param ms When, as for trace_value().
    /// @param text The label.
    virtual void trace_event(const std::string& track, double ms, const std::string& text) = 0;
    /// Sets a field on the plugin's settings page as if the user had: the page shows it, it's saved, and on_change
    /// gets it. Any thread; it only queues the change, which the UI thread applies later. For a value the plugin
    /// changes itself, such as a toggle flipped by its own shortcut (set_setting() saves but doesn't show it).
    /// @param key The field's key.
    /// @param value Its new value, as the field takes it; an invalid one is logged and dropped.
    virtual void set_field(const std::string& key, const std::string& value) = 0;
};

/// What rty_plugin_info() returns. The first three fields never move, so any version of the app can read them.
struct Info {
    char magic[8];                    ///< RTY_PLUGIN_MAGIC
    uint32_t abi_version;             ///< ABI_VERSION when the plugin was built
    char compiler[128];               ///< __VERSION__ of the plugin's compiler
    Kind kind;                        ///< what create() makes
    const char* name;                 ///< the plugin's name, e.g. "whisper-engine"
    const char* version;              ///< the plugin's version, e.g. "1.9.6"
    const char* license;              ///< its license, an SPDX id, e.g. "MIT"
    const models::ModelInfo* models;  ///< engine and translator plugins: the model catalog
    size_t model_count;               ///< the catalog's length
    void* (*create)(Host& host);      ///< a new Engine*, Output*, Detector*, Denoiser* or Translator*, by kind
    void (*destroy)(void* object);    ///< destroys what create() made
    const char* display_name;         ///< its name in plain words, e.g. "VRChat chatbox"; "": name
    const char* description;          ///< what it does, one plain sentence; "": none
    const char* icon;  ///< a glyph code of Segoe Fluent Icons / MDL2 Assets in hex, e.g. "E8BD"; "": a generic one
};

/// The type of the function every plugin exports as INFO_EXPORT.
using InfoFunction = const Info* (*)();
/// The name a plugin's InfoFunction is exported under.
constexpr const char* INFO_EXPORT = "rty_plugin_info";

/// @}

}  // namespace rty::plugins

/// @addtogroup plugin_api
/// @{

/// Makes the plugin's object; every plugin defines it, and rty_add_plugin() wires it into the plugin's Info.
/// @param host What the app offers the plugin, valid until rty_plugin_destroy().
/// @return A new models::Engine*, outputs::Output*, audio::Detector*, audio::Denoiser* or models::Translator*, by the
/// plugin's kind.
void* rty_plugin_create(rty::plugins::Host& host);
/// Destroys what rty_plugin_create() made; every plugin defines it.
/// @param object The object.
void rty_plugin_destroy(void* object);
/// An engine or translator plugin's model catalog; those plugins define it, with rty_plugin_model_count.
extern const rty::models::ModelInfo rty_plugin_models[];
/// The length of rty_plugin_models.
extern const size_t rty_plugin_model_count;

/// @}
