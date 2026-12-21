// Test engine: reports how many samples it got. Exercises the plugin ABI without a model or GPU. With the environment
// variable RTY_ECHO_DELAY_MS it takes that long for each clip and load, like a big model on a slow graphics card.
#include <windows.h>
#include <cstdlib>
#include "rty/plugins/plugin_api.h"

namespace {

class EchoEngine : public rty::models::Engine {
public:
    explicit EchoEngine(rty::plugins::Host& host) : log_(host.log()) { LOG_INFO(log_, "created"); }
    ~EchoEngine() override { LOG_INFO(log_, "destroyed"); }

    bool load(const std::wstring&) override {
        delay();
        return true;
    }

    void process(const float*, size_t count, std::vector<rty::models::Result>& out) override {
        delay();
        rty::models::Result r;
        r.text = "echo " + std::to_string(count) + " samples";
        r.flags = rty::models::RESULT_FINAL;
        r.language = "en";
        r.confidence = 1;
        r.data = "from the echo engine";
        out.push_back(r);
    }

private:
    static void delay() {
        if (const char* ms = std::getenv("RTY_ECHO_DELAY_MS")) Sleep((DWORD)std::atoi(ms));
    }

    rty::logging::Logger log_;
};

}  // namespace

const rty::models::ModelInfo rty_plugin_models[] = {
    // The app tests serve it from core/tests/http_server.h (--catalog-url): 16 MiB of test_http::file_byte().
    {"echo-tiny", "https://example.invalid/echo-tiny.bin",
     "136c0a30d6325e8cdc39f61eb6fbab76666eb254877878fe7cc35d9b6ec584a7", "MIT", 16 << 20, 1, "Test model",
     "Echoes what it hears", true},
    {"echo-other", "https://example.invalid/echo-other.bin",  // the same file, for a change of mind
     "136c0a30d6325e8cdc39f61eb6fbab76666eb254877878fe7cc35d9b6ec584a7", "MIT", 16 << 20, 1, "Other test model",
     "Echoes what it hears, too", false},
};
const size_t rty_plugin_model_count = 2;

void* rty_plugin_create(rty::plugins::Host& host) { return static_cast<rty::models::Engine*>(new EchoEngine(host)); }
void rty_plugin_destroy(void* object) { delete static_cast<rty::models::Engine*>(object); }
