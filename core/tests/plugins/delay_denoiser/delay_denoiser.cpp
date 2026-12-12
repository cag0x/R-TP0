// Test denoiser: halves the audio, 30 ms late. Exercises the denoiser kind and the chain taking its delay out.
#include <deque>
#include "rty/plugins/plugin_api.h"

namespace {

class DelayDenoiser : public rty::audio::Denoiser {
public:
    explicit DelayDenoiser(rty::plugins::Host&) {}
    void reset() override { line_.assign(DELAY, 0.0f); }
    size_t delay_samples() const override { return DELAY; }
    void process(const float* samples, size_t count, std::vector<float>& out) override {
        for (size_t i = 0; i < count; ++i) {
            line_.push_back(samples[i] * 0.5f);
            out.push_back(line_.front());
            line_.pop_front();
        }
    }

private:
    static constexpr size_t DELAY = 480;  // 30 ms
    std::deque<float> line_ = std::deque<float>(DELAY, 0.0f);
};

}  // namespace

void* rty_plugin_create(rty::plugins::Host& host) {
    return static_cast<rty::audio::Denoiser*>(new DelayDenoiser(host));
}
void rty_plugin_destroy(void* object) { delete static_cast<rty::audio::Denoiser*>(object); }
