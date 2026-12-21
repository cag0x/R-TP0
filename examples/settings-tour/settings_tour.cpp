/// @file
/// The settings-tour example plugin: a settings page with every kind of field and every option a field has, the
/// plugin's own data, and a switch that the plugin's own shortcut flips. The output itself only logs what it hears.
/// To make it yours: change its name in CMakeLists.txt first. Then keep the fields you need in make_page(), and use
/// their values where on_result() does.
#include <windows.h>
#include <atomic>
#include <fstream>
#include <filesystem>
#include <map>
#include <string>
#include <thread>
#include "rty/core/hotkey.h"  // parses a Hotkey field's value for RegisterHotKey
#include "rty/plugins/plugin_api.h"

namespace {

using rty::plugins::Field;

/// The page. A field is {key, label, type, default}; everything else is set by name, and only where it's needed.
/// @return The page, without its on_change.
rty::plugins::SettingsPage make_page() {
    rty::plugins::SettingsPage page;
    page.title = "Settings tour";
    page.description = "An example plugin: one setting of every kind";

    // Fields without a group come first, under no heading.
    Field paused{"paused", "Pause", Field::Type::Bool, "false"};
    paused.description = "While on, nothing is logged";
    Field shortcut{"shortcut", "Pause or go on", Field::Type::Hotkey, ""};  // "": none until the user picks one
    shortcut.description = "Works everywhere, also inside games, while this output is on";

    Field prefix{"prefix", "Text before each line", Field::Type::Text, "Heard"};
    prefix.group = "Each line";
    Field letters{"letters", "Letters", Field::Type::Choice, "as-is"};
    letters.group = "Each line";
    letters.choices = {"as-is", "upper"};  // what's saved, and what on_change gets
    letters.choice_labels = {"As they are", "Capitals"};
    Field repeat{"repeat", "Repeat", Field::Type::Int, "1"};
    repeat.group = "Each line";
    repeat.description = "How often each line is logged";
    repeat.min = 1, repeat.max = 5;
    repeat.unit = "×";  // shown after the number, never in the label
    repeat.style = Field::Style::Slider;
    Field longest{"longest", "Longest line", Field::Type::Int, "0"};  // an Int with choices: a drop-down of named steps
    longest.group = "Each line";
    longest.min = 0, longest.max = 200;
    longest.choices = {"0", "40", "200"};
    longest.choice_labels = {"Any length", "40 letters", "200 letters"};
    Field numbered{"numbered", "Number the lines", Field::Type::Bool, "false"};
    numbered.group = "Each line";
    Field first{"first", "First number", Field::Type::Int, "1"};
    first.group = "Each line";
    first.description = "Counts from the next time this output is turned on";
    first.min = 0, first.max = 1000;
    first.depends_on = "numbered";  // shown under that switch while it's on

    // These three are only logged when the output starts: what to do with them is up to a real plugin.
    Field color{"color", "Color", Field::Type::Color, "#FFFFFFFF"};  // #RRGGBBAA
    color.group = "Only shown";
    Field folder{"folder", "Folder", Field::Type::Folder, ""};
    folder.group = "Only shown";
    Field file{"file", "Text file", Field::Type::File, ""};
    file.group = "Only shown";
    file.filter = "Text file|*.txt;*.md";

    Field least{"least_sure", "Skip unsure lines", Field::Type::Int, "0"};
    least.description = "Lines the speech model is less sure of than this aren't logged";
    least.group = "Details";
    least.min = 0, least.max = 100;
    least.unit = "%";
    least.advanced = true;  // only with "Show advanced settings"

    page.fields = {paused, shortcut, prefix, letters, repeat, longest, numbered, first, color, folder, file, least};
    return page;
}

/// The plugin's object. The app calls everything here on its UI thread, except keys(), which is a thread of our own.
class SettingsTour : public rty::outputs::Output {
public:
    /// Registers the page and counts the app's starts in the plugin's own settings.
    /// @param host What the app offers the plugin.
    explicit SettingsTour(rty::plugins::Host& host) : host_(host), log_("Tour", host.log()) {
        auto page = make_page();
        // The app calls this for every field before start(), with its saved value, then on every change. The values
        // are always valid for their field, so std::stoi() can't throw below.
        page.on_change = [this](const std::string& key, const std::string& value) {
            values_[key] = value;
            if (key == "paused") paused_ = value == "true";
            if (key == "shortcut" && keys_.joinable()) stop_keys(), start_keys();
        };
        host.register_settings_page(page);

        // A setting of the plugin's own, on no page: kept in the same settings.ini, so give it a key no field has.
        int starts = std::atoi(host.setting("starts", "0").c_str()) + 1;
        host.set_setting("starts", std::to_string(starts));
        LOG_INFO(log_, "start number %d", starts);
    }
    /// Stops the shortcut's thread if it still runs.
    ~SettingsTour() override { stop(); }

    /// Logs every setting's value and starts to listen for the shortcut.
    /// @return Always true.
    bool start() override {
        for (auto& [key, value] : values_) LOG_INFO(log_, "%s = \"%s\"", key.c_str(), value.c_str());
        number_ = std::stoi(values_["first"]);
        start_keys();
        return true;
    }

    /// Logs a settled line the way the page says.
    /// @param result The result.
    void on_result(const rty::models::Result& result) override {
        if (paused_ || !(result.flags & rty::models::RESULT_FINAL)) return;
        // confidence is -1 when the engine doesn't know: such a line is never skipped
        if (result.confidence >= 0 && result.confidence * 100 < (float)std::stoi(values_["least_sure"])) return;
        std::wstring text = rty::widen(result.text);  // UTF-16, so that letters are counted and changed, not bytes
        if (size_t longest = (size_t)std::stoi(values_["longest"]); longest && text.size() > longest)
            text.resize(longest);
        if (values_["letters"] == "upper") CharUpperBuffW(text.data(), (DWORD)text.size());
        std::string line = values_["prefix"] + ": " + rty::narrow(text);
        if (values_["numbered"] == "true") line = std::to_string(number_++) + ". " + line;
        for (int i = std::stoi(values_["repeat"]); i > 0; --i) LOG_INFO(log_, "%s", line.c_str());
        ++logged_;
    }

    /// Stops listening for the shortcut and keeps the number of lines logged in a file of the plugin's own.
    void stop() override {
        if (!keys_.joinable()) return;  // not started
        stop_keys();
        std::ofstream(std::filesystem::path(host_.data_dir()) / L"lines-logged.txt") << logged_ << "\n";
    }

private:
    /// Starts the shortcut's thread.
    void start_keys() {
        keys_ = std::thread([this, text = values_["shortcut"]] { keys(text); });
        while (!keys_id_) Sleep(1);  // until stop_keys() can reach it
    }
    /// Ends the shortcut's thread.
    void stop_keys() {
        PostThreadMessageW(keys_id_, WM_QUIT, 0, 0);
        keys_.join();
        keys_id_ = 0;
    }
    /// The shortcut's thread: Windows sends a global shortcut to the thread that registered it. It flips the page's
    /// switch with set_field(), as if the user had: the page shows it, it's saved, and on_change gets it.
    /// @param text The shortcut, "" for none.
    void keys(const std::string& text) {
        MSG m;
        PeekMessageW(&m, nullptr, WM_USER, WM_USER, PM_NOREMOVE);  // makes the thread's message queue
        rty::hotkey::Combo combo;
        std::string why;
        if (rty::hotkey::parse(text, combo, why) && combo.vk &&
            !RegisterHotKey(nullptr, 1, combo.mods | MOD_NOREPEAT, combo.vk))
            LOG_WARN(log_, "another program already has the shortcut %s", text.c_str());
        keys_id_ = GetCurrentThreadId();
        while (GetMessageW(&m, nullptr, 0, 0) > 0)
            if (m.message == WM_HOTKEY) host_.set_field("paused", paused_ ? "false" : "true");
        UnregisterHotKey(nullptr, 1);
    }

    rty::plugins::Host& host_;                   ///< the app
    rty::logging::Logger log_;                   ///< [Tour][settings-tour]...: a logger for a part of the plugin
    std::map<std::string, std::string> values_;  ///< every field's value, by key
    std::atomic<bool> paused_{false};            ///< the Pause switch, for both threads
    int number_ = 0;                             ///< the next line's number
    int logged_ = 0;                             ///< how many lines were logged since the app started
    std::thread keys_;                           ///< listens for the shortcut while the output is on
    std::atomic<DWORD> keys_id_{0};              ///< that thread, once it can be sent messages
};

}  // namespace

void* rty_plugin_create(rty::plugins::Host& host) { return static_cast<rty::outputs::Output*>(new SettingsTour(host)); }
void rty_plugin_destroy(void* object) { delete static_cast<rty::outputs::Output*>(object); }
