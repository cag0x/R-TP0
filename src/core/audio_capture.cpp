#include "core/audio_capture.h"
#include <mutex>
#include "core/audio_file.h"
#include "miniaudio.h"

namespace rty::audio {

struct Capture::Impl {
    ma_device device;  // must not move once initialised: Impl lives on the heap
    bool started = false;
    std::mutex mutex;
    std::vector<float> samples;

    static void on_data(ma_device* d, void*, const void* input, ma_uint32 frames) {  // miniaudio's audio thread
        auto* self = (Impl*)d->pUserData;
        auto* in = (const float*)input;
        std::lock_guard<std::mutex> lock(self->mutex);
        self->samples.insert(self->samples.end(), in, in + frames);
        size_t max = (size_t)MAX_SECONDS * SAMPLE_RATE;
        if (self->samples.size() > max) self->samples.erase(self->samples.begin(), self->samples.end() - max);
    }
};

Capture::Capture() : impl_(std::make_unique<Impl>()) {}
Capture::~Capture() { stop(); }

bool Capture::start_loopback(std::string& why) {
    stop();
    ma_device_config config = ma_device_config_init(ma_device_type_loopback);
    config.capture.pDeviceID = nullptr;  // default playback device
    config.capture.format = ma_format_f32;
    config.capture.channels = 1;  // miniaudio mixes down and resamples for us
    config.sampleRate = SAMPLE_RATE;
    config.dataCallback = Impl::on_data;
    config.pUserData = impl_.get();
    ma_backend wasapi = ma_backend_wasapi;  // loopback exists only on WASAPI
    ma_context_config context_config = ma_context_config_init();
    static ma_context context;  // shared by every capture for the app's lifetime
    static bool context_ok = ma_context_init(&wasapi, 1, &context_config, &context) == MA_SUCCESS;
    if (!context_ok) return why = "can't start WASAPI", false;
    ma_result r = ma_device_init(&context, &config, &impl_->device);
    if (r != MA_SUCCESS) return why = std::string("can't open the default output: ") + ma_result_description(r), false;
    r = ma_device_start(&impl_->device);
    if (r != MA_SUCCESS) {
        ma_device_uninit(&impl_->device);
        return why = std::string("can't start recording: ") + ma_result_description(r), false;
    }
    impl_->started = true;
    return true;
}

void Capture::stop() {
    if (!impl_->started) return;
    ma_device_uninit(&impl_->device);  // stops it and waits for the audio thread
    impl_->started = false;
}

bool Capture::running() const { return impl_->started; }

std::string Capture::device_name() const {
    if (!impl_->started) return "";
    char name[256] = "";
    ma_device_get_name(&impl_->device, ma_device_type_capture, name, sizeof name, nullptr);
    return name;
}

std::vector<float> Capture::take() {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    std::vector<float> out;
    out.swap(impl_->samples);
    return out;
}

}  // namespace rty::audio
