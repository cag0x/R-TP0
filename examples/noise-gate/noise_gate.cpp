/// @file
/// The noise-gate example plugin: a denoiser that turns the sound down while it's quiet. It looks 30 ms ahead, so that
/// the gate is open before a word begins, and so it shows the one rule special to denoisers: the cleaned sound comes
/// out a fixed delay late, and delay_samples() tells the app how much.
/// To make it yours: change its name in CMakeLists.txt first, then what process() does to each sample, and say your own
/// delay.
#include <atomic>
#include <cmath>
#include <deque>
#include <string>
#include "rty/plugins/plugin_api.h"

namespace {

using rty::plugins::Field;

/// The plugin's object. reset() and process() come on the audio's thread and must be quick; on_change comes on the UI
/// thread, so the setting both use is atomic.
class NoiseGate : public rty::audio::Denoiser {
public:
    /// Registers the settings page.
    /// @param host What the app offers the plugin.
    explicit NoiseGate(rty::plugins::Host& host) {
        rty::plugins::SettingsPage page;
        page.title = "Noise gate";
        Field level{"level", "Level", Field::Type::Int, "2"};
        level.description = "Everything quieter than this is turned down";
        level.min = 1, level.max = 100;
        level.unit = "%";
        page.fields = {level};
        page.on_change = [this](const std::string& key, const std::string& value) {
            if (key == "level") level_ = std::stoi(value) / 100.0;  // safe: the app only passes valid values
        };
        host.register_settings_page(page);
    }

    /// Starts a new stream: silence in the line, the gate closed.
    void reset() override {
        line_.assign(DELAY, 0.0f);
        sum_ = 0, gain_ = CLOSED;
    }

    /// @return How far the output lags the input; it may never change.
    size_t delay_samples() const override { return DELAY; }

    /// Cleans the next audio: each sample goes into the line, and the one from 30 ms ago comes out.
    /// @param samples The audio.
    /// @param count How many samples.
    /// @param out Gets exactly as many.
    void process(const float* samples, size_t count, std::vector<float>& out) override {
        for (size_t i = 0; i < count; ++i) {
            line_.push_back(samples[i]);
            sum_ += std::fabs(samples[i]) - std::fabs(line_.front());  // the level of the 30 ms to come
            double target = sum_ / (double)DELAY > level_ ? 1.0 : CLOSED;
            gain_ += (target - gain_) * 0.01;  // over a few ms: a sudden step would click
            out.push_back((float)(line_.front() * gain_));
            line_.pop_front();
        }
    }

private:
    static constexpr size_t DELAY = 30 * 16;  ///< 30 ms at 16 kHz
    static constexpr double CLOSED = 0.1;     ///< the closed gate's gain: quieter, not silent

    std::atomic<double> level_{0.02};  ///< setting: the gate opens above this mean level, 0 to 1
    std::deque<float> line_ = std::deque<float>(DELAY, 0.0f);  ///< the last 30 ms heard
    double sum_ = 0;                                           ///< their levels added up
    double gain_ = CLOSED;                                     ///< the gain now
};

}  // namespace

void* rty_plugin_create(rty::plugins::Host& host) { return static_cast<rty::audio::Denoiser*>(new NoiseGate(host)); }
void rty_plugin_destroy(void* object) { delete static_cast<rty::audio::Denoiser*>(object); }
