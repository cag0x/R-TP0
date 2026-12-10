// Test engine: reports how many samples it got. Exercises the plugin ABI without a model or GPU.
#include "rty/plugins/plugin_api.h"

namespace {

class EchoEngine : public rty::models::Engine {
public:
    explicit EchoEngine(rty::plugins::Host& host) : log_(host.log()) { LOG_INFO(log_, "created"); }
    ~EchoEngine() override { LOG_INFO(log_, "destroyed"); }

    bool load(const std::wstring&) override { return true; }

    void process(const float*, size_t count, std::vector<rty::models::Result>& out) override {
        rty::models::Result r;
        r.text = "echo " + std::to_string(count) + " samples";
        r.flags = rty::models::RESULT_FINAL;
        r.language = "en";
        r.confidence = 1;
        r.data = "from the echo engine";
        out.push_back(r);
    }

private:
    rty::logging::Logger log_;
};

}  // namespace

const rty::models::ModelInfo rty_plugin_models[] = {
    {"echo-tiny", "https://example.invalid/echo-tiny.bin", "0", "MIT", 1, 1},
};
const size_t rty_plugin_model_count = 1;

void* rty_plugin_create(rty::plugins::Host& host) { return static_cast<rty::models::Engine*>(new EchoEngine(host)); }
void rty_plugin_destroy(void* object) { delete static_cast<rty::models::Engine*>(object); }
