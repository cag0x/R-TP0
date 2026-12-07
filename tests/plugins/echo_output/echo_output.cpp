// Test output: logs what it gets. Exercises the plugin ABI and logging through the Host.
#include "plugins/plugin_api.h"

namespace {

class EchoOutput : public rty::outputs::Output {
public:
    explicit EchoOutput(rty::plugins::Host& host) : log_("Sender", host.log()) {}  // a child logger, as in real plugins
    bool start() override {
        LOG_INFO(log_, "started");
        return true;
    }
    void on_result(const rty::models::Result& r) override {
        LOG_INFO(log_, "got \"%s\" flags=%u", r.text.c_str(), r.flags);
    }
    void stop() override { LOG_INFO(log_, "stopped"); }

private:
    rty::logging::Logger log_;
};

}  // namespace

void* rty_plugin_create(rty::plugins::Host& host) { return static_cast<rty::outputs::Output*>(new EchoOutput(host)); }
void rty_plugin_destroy(void* object) { delete static_cast<rty::outputs::Output*>(object); }
