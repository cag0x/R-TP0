// Test translator: answers "[<target>] <text>", after the sentences before it as "(<count> before)". Exercises the
// translator ABI without a model. With the environment variable RTY_ECHO_DELAY_MS it takes that long for each sentence,
// like a language model on a busy graphics card; with RTY_ECHO_NO_KEY it acts as a service without its API key.
#include <windows.h>
#include <cstdlib>
#include "rty/plugins/plugin_api.h"

namespace {

using rty::models::Translation;
using rty::models::TranslationStatus;

class EchoTranslator : public rty::models::Translator {
public:
    explicit EchoTranslator(rty::plugins::Host& host) : log_(host.log()) { LOG_INFO(log_, "created"); }
    ~EchoTranslator() override { LOG_INFO(log_, "destroyed"); }

    bool load(const std::wstring&) override { return true; }

    Translation translate(const rty::models::TranslationRequest& request) override {
        if (const char* ms = std::getenv("RTY_ECHO_DELAY_MS")) Sleep((DWORD)std::atoi(ms));
        if (std::getenv("RTY_ECHO_NO_KEY")) return {TranslationStatus::NeedsAuthorization, "", "No API key yet"};
        std::string before = request.before.empty() ? "" : " (" + std::to_string(request.before.size()) + " before)";
        return {TranslationStatus::Ok, "[" + request.target + "] " + request.text + before, ""};
    }

private:
    rty::logging::Logger log_;
};

}  // namespace

const rty::models::ModelInfo rty_plugin_models[] = {
    {"echo-words", "https://example.invalid/echo-words.bin",
     "136c0a30d6325e8cdc39f61eb6fbab76666eb254877878fe7cc35d9b6ec584a7", "MIT", 16 << 20, 1, "Test translation model",
     "Marks what it translates", true},
};
const size_t rty_plugin_model_count = 1;

void* rty_plugin_create(rty::plugins::Host& host) {
    return static_cast<rty::models::Translator*>(new EchoTranslator(host));
}
void rty_plugin_destroy(void* object) { delete static_cast<rty::models::Translator*>(object); }
