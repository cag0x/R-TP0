// Test detector: a cell is speech when its mean level is over the "level" setting. Exercises the detector kind.
#include <cmath>
#include <string>
#include "rty/plugins/plugin_api.h"

namespace {

using rty::plugins::Field;

class LevelDetector : public rty::audio::Detector {
public:
    explicit LevelDetector(rty::plugins::Host& host) : log_("Level", host.log()) {
        rty::plugins::SettingsPage page;
        page.title = "Level detector";
        page.fields = {{"level", "Level", Field::Type::Int, "10", 1, 100, {}, false, "Speech above this, in %"}};
        page.on_change = [this](const std::string& key, const std::string& value) {
            if (key == "level") level_ = std::stoi(value) / 100.0;  // safe: the app only passes valid values
        };
        host.register_settings_page(page);
    }
    void reset(int cell_ms) override {
        cell_samples_ = (size_t)16 * (size_t)cell_ms;
        sum_ = 0, count_ = 0;
        LOG_INFO(log_, "reset, %d ms cells", cell_ms);
    }
    void feed(const float* samples, size_t count, std::vector<float>& speech) override {
        for (size_t i = 0; i < count; ++i) {
            sum_ += std::fabs(samples[i]);
            if (++count_ < cell_samples_) continue;
            speech.push_back(sum_ / (double)count_ > level_ ? 1.0f : 0.0f);
            sum_ = 0, count_ = 0;
        }
    }

private:
    rty::logging::Logger log_;
    double level_ = 0.1;
    size_t cell_samples_ = 320, count_ = 0;
    double sum_ = 0;
};

}  // namespace

void* rty_plugin_create(rty::plugins::Host& host) {
    return static_cast<rty::audio::Detector*>(new LevelDetector(host));
}
void rty_plugin_destroy(void* object) { delete static_cast<rty::audio::Detector*>(object); }
