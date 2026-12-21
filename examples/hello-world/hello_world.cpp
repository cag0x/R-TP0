/// @file
/// The hello-world example plugin: an output that writes each settled subtitle line to the log, after a greeting set
/// on its own settings page. The plugin-development guide (docs/pages/writing_a_plugin.md) walks through it. It is
/// built on its own with `make plugin examples/hello-world`, and never shipped. To make it yours, change its name in
/// CMakeLists.txt first, then what on_result() does with the text.
#include <string>
#include "rty/plugins/plugin_api.h"  // all a plugin includes: the Host, settings fields, Output and Engine

namespace {

/// The plugin's object. The app calls start() when the user turns the output on, on_result() for every result while
/// it is on, and stop(); all of them, and the settings page's on_change, on its UI thread.
class HelloWorld : public rty::outputs::Output {
public:
    /// Registers the settings page; the app calls on_change once with the saved greeting before start().
    /// @param host What the app offers the plugin: its logger, its settings, its settings page.
    explicit HelloWorld(rty::plugins::Host& host) : log_(host.log()) {
        rty::plugins::SettingsPage page;
        page.title = "Hello world";
        // key, label, type, default, min, max, choices, advanced, and a one-sentence description in plain words
        page.fields = {{"greeting",
                        "Greeting",
                        rty::plugins::Field::Type::Text,
                        "Hello",
                        0,
                        0,
                        {},
                        false,
                        "What the plugin says before each sentence"}};
        page.on_change = [this](const std::string& key, const std::string& value) {
            if (key == "greeting") greeting_ = value;
        };
        host.register_settings_page(page);
    }

    /// @return Always true: there is nothing to open.
    bool start() override {
        LOG_INFO(log_, "%s, world", greeting_.c_str());
        return true;
    }

    /// Logs settled lines only: a partial result is replaced by the next one.
    /// @param result The result.
    void on_result(const rty::models::Result& result) override {
        if (result.flags & rty::models::RESULT_FINAL) LOG_INFO(log_, "%s: %s", greeting_.c_str(), result.text.c_str());
    }

    void stop() override { LOG_INFO(log_, "goodbye"); }

private:
    const rty::logging::Logger& log_;  ///< tagged [hello-world][Plugins][App]; valid as long as the plugin
    std::string greeting_;             ///< the settings page's greeting
};

}  // namespace

// The two functions every plugin defines; rty_add_plugin() generates the rest (its Info, with the magic and ABI).
void* rty_plugin_create(rty::plugins::Host& host) { return static_cast<rty::outputs::Output*>(new HelloWorld(host)); }
void rty_plugin_destroy(void* object) { delete static_cast<rty::outputs::Output*>(object); }
