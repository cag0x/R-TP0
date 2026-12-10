// Test output: logs what it gets, and registers a settings page with one field of every type.
// Exercises the plugin ABI, logging through the Host, and the settings page API.
#include <thread>
#include "rty/plugins/plugin_api.h"

namespace {

using rty::plugins::Field;

class EchoOutput : public rty::outputs::Output {
public:
    explicit EchoOutput(rty::plugins::Host& host)
        : host_(host), log_("Sender", host.log()) {  // a child logger, as in real plugins
        rty::plugins::SettingsPage page;
        page.title = "Echo output";
        page.fields = {
            {"prefix", "Prefix", Field::Type::Text, "echo"},
            {"repeat", "Repeat", Field::Type::Int, "1", 1, 5},
            {"loud", "Loud", Field::Type::Bool, "false"},
            {"mood", "Mood", Field::Type::Choice, "calm", 0, 0, {"calm", "happy", "grumpy"}},
            {"tint", "Tint", Field::Type::Color, "#FFFFFFFF"},
        };
        page.on_change = [this](const std::string& key, const std::string& value) {
            if (key == "prefix") prefix_ = value;
            if (key == "repeat") repeat_ = std::stoi(value);  // safe: the app only passes valid values
            LOG_INFO(log_, "on_change %s = %s", key.c_str(), value.c_str());
        };
        host.register_settings_page(page);
    }
    bool start() override {
        LOG_INFO(log_, "started");
        return true;
    }
    void on_result(const rty::models::Result& r) override {
        // "set-field <key> <value>": sets its own page's field from another thread, as a plugin's shortcut would
        if (r.text.rfind("set-field ", 0) == 0) {
            std::string rest = r.text.substr(10);
            size_t sp = rest.find(' ');
            std::thread([&] { host_.set_field(rest.substr(0, sp), rest.substr(sp + 1)); }).join();
        }
        for (int i = 0; i < repeat_; ++i)
            LOG_INFO(log_, "%s: got \"%s\" flags=%u", prefix_.c_str(), r.text.c_str(), r.flags);
    }
    void stop() override { LOG_INFO(log_, "stopped"); }

private:
    rty::plugins::Host& host_;
    rty::logging::Logger log_;
    std::string prefix_;
    int repeat_ = 1;
};

}  // namespace

void* rty_plugin_create(rty::plugins::Host& host) { return static_cast<rty::outputs::Output*>(new EchoOutput(host)); }
void rty_plugin_destroy(void* object) { delete static_cast<rty::outputs::Output*>(object); }
