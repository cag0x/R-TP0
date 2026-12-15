/// @file
/// The level-detector example plugin: a speech detector that takes everything loud enough for speech. It shows how a
/// detector answers: one probability per cell of audio, in order, whatever the size of the blocks it gets.
/// To make it yours: change its name in CMakeLists.txt first, then put your own decision where feed() compares the
/// level.
#include <atomic>
#include <cmath>
#include <string>
#include "rty/plugins/plugin_api.h"

namespace {

using rty::plugins::Field;

/// The plugin's object. reset() and feed() come on the audio's thread and must be quick; on_change comes on the UI
/// thread, so the setting both use is atomic.
class LevelDetector : public rty::audio::Detector {
public:
    /// Registers the settings page.
    /// @param host What the app offers the plugin.
    explicit LevelDetector(rty::plugins::Host& host) : log_("Level", host.log()) {
        rty::plugins::SettingsPage page;
        page.title = "Level detector";
        Field level{"level", "Level", Field::Type::Int, "10"};
        level.description = "Everything louder than this counts as speech";
        level.min = 1, level.max = 100;
        level.unit = "%";
        page.fields = {level};
        page.on_change = [this](const std::string& key, const std::string& value) {
            if (key == "level") level_ = std::stoi(value) / 100.0;  // safe: the app only passes valid values
        };
        host.register_settings_page(page);
    }

    /// Starts a new stream: the next feed() begins with cell 0.
    /// @param cell_ms How long a cell is.
    void reset(int cell_ms) override {
        cell_samples_ = (size_t)16 * (size_t)cell_ms;  // 16 kHz
        sum_ = 0, count_ = 0;
        LOG_INFO(log_, "reset, %d ms cells", cell_ms);
    }

    /// Hears the next audio and answers every cell it completes; the rest waits for the next call.
    /// @param samples The audio.
    /// @param count How many samples: any number, not whole cells.
    /// @param speech Gets 1 (speech) or 0 for each completed cell; a detector that isn't sure says something between.
    void feed(const float* samples, size_t count, std::vector<float>& speech) override {
        for (size_t i = 0; i < count; ++i) {
            sum_ += std::fabs(samples[i]);
            if (++count_ < cell_samples_) continue;
            speech.push_back(sum_ / (double)count_ > level_ ? 1.0f : 0.0f);
            sum_ = 0, count_ = 0;
        }
    }

private:
    rty::logging::Logger log_;               ///< [Level][level-detector]...
    std::atomic<double> level_{0.1};         ///< setting: speech is above this mean level, 0 to 1
    size_t cell_samples_ = 320, count_ = 0;  ///< a cell's length, and how much of the current one was heard
    double sum_ = 0;                         ///< the current cell's levels added up
};

}  // namespace

void* rty_plugin_create(rty::plugins::Host& host) {
    return static_cast<rty::audio::Detector*>(new LevelDetector(host));
}
void rty_plugin_destroy(void* object) { delete static_cast<rty::audio::Detector*>(object); }
