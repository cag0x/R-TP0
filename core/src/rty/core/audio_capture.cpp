/// @file
/// Implementation of rty/core/audio_capture.h.
/// @ingroup core_audio
#include "rty/core/audio_capture.h"
#include <algorithm>
#include <atomic>
#include <mutex>
#include <thread>
#include "rty/core/audio_file.h"
#include "miniaudio.h"

namespace rty::audio {

/// The capture's miniaudio device and the samples it delivered.
struct Capture::Impl {
    ma_device device;                              ///< must not move once initialised: Impl lives on the heap
    bool started = false;                          ///< whether device is initialised and running
    std::mutex mutex;                              ///< guards samples
    std::vector<float> samples;                    ///< captured, not yet taken; the last MAX_SECONDS at most
    std::chrono::steady_clock::time_point oldest;  ///< when samples' first one arrived
    Capture::Sink sink;                            ///< gets the audio as it arrives, if set; else it's kept for take()

    /// miniaudio's data callback, on its audio thread: keeps the new samples.
    /// @param d The device; its pUserData is the Impl.
    /// @param input The captured frames: mono floats at 16 kHz.
    /// @param frames How many.
    static void on_data(ma_device* d, void*, const void* input, ma_uint32 frames) {
        auto* self = (Impl*)d->pUserData;
        auto* in = (const float*)input;
        if (self->sink) return self->sink(in, frames);
        std::lock_guard<std::mutex> lock(self->mutex);
        if (self->samples.empty()) self->oldest = std::chrono::steady_clock::now();
        self->samples.insert(self->samples.end(), in, in + frames);
        size_t max = (size_t)MAX_SECONDS * SAMPLE_RATE;
        if (self->samples.size() > max) self->samples.erase(self->samples.begin(), self->samples.end() - max);
    }
};

Capture::Capture() : impl_(std::make_unique<Impl>()) {}
Capture::~Capture() { stop(); }

const char* driver_name(Driver driver) {
    return driver == Driver::Wasapi ? "WASAPI" : driver == Driver::DirectSound ? "DirectSound" : "MME";
}

/// A driver's context, shared by every capture, started on its first call.
/// @param driver The driver.
/// @param why Why it couldn't start, when it couldn't.
/// @return The context, or nullptr.
static ma_context* context(Driver driver, std::string& why) {
    static ma_context ctx[3];  // one per Driver, for the app's lifetime
    static bool tried[3], ok[3];
    static std::mutex mutex;
    std::lock_guard<std::mutex> lock(mutex);
    int i = (int)driver;
    if (!tried[i]) {
        static const ma_backend backends[3] = {ma_backend_wasapi, ma_backend_dsound, ma_backend_winmm};
        ma_context_config context_config = ma_context_config_init();
        ok[i] = ma_context_init(&backends[i], 1, &context_config, &ctx[i]) == MA_SUCCESS;
        tried[i] = true;
    }
    if (!ok[i]) why = std::string("can't start ") + driver_name(driver);
    return ok[i] ? &ctx[i] : nullptr;
}

/// A driver's devices, copied: ma_context_get_devices() returns a buffer that the next call, on any thread, reuses.
struct Found {
    std::vector<ma_device_info> outputs;  ///< the outputs
    std::vector<ma_device_info> inputs;   ///< the inputs
};

/// Lists a driver's devices.
/// @param ctx The driver's context.
/// @param found Gets them.
/// @return False if they can't be listed.
static bool find_devices(ma_context* ctx, Found& found) {
    auto add = [](ma_context*, ma_device_type type, const ma_device_info* info, void* to) -> ma_bool32 {
        auto* f = (Found*)to;
        (type == ma_device_type_playback ? f->outputs : f->inputs).push_back(*info);
        return MA_TRUE;
    };
    return ma_context_enumerate_devices(ctx, add, &found) == MA_SUCCESS;
}

static std::atomic<int> s_slow_ms{0};  ///< slow_devices_for_test()

void slow_devices_for_test(int ms) { s_slow_ms = ms; }

std::vector<Device> list_devices(std::string& why) {
    std::this_thread::sleep_for(std::chrono::milliseconds(s_slow_ms));
    std::vector<Device> out;
    for (Driver driver : {Driver::Wasapi, Driver::DirectSound, Driver::Mme}) {
        std::string failed;
        ma_context* ctx = context(driver, failed);
        Found found;
        if (!ctx || !find_devices(ctx, found)) {
            why += (why.empty() ? "" : "; ") +
                   (failed.empty() ? std::string("can't list the ") + driver_name(driver) + " devices" : failed);
            continue;
        }
        if (driver == Driver::Wasapi)  // loopback exists only on WASAPI
            for (auto& d : found.outputs) out.push_back({d.name, true, driver, d.isDefault != 0});
        for (auto& d : found.inputs) out.push_back({d.name, false, driver, d.isDefault != 0});
    }
    return out;
}

bool Capture::start(const Device* device, std::string& why, Sink sink) {
    stop();
    std::this_thread::sleep_for(std::chrono::milliseconds(s_slow_ms));
    impl_->sink = std::move(sink);  // the device is stopped: its thread doesn't read it now
    ma_context* ctx = context(device ? device->driver : Driver::Wasapi, why);
    if (!ctx) return false;
    ma_device_id id;
    if (device) {  // found by name: ids aren't kept across listings
        Found found;
        if (!find_devices(ctx, found)) return why = "can't list the audio devices", false;
        auto& list = device->output ? found.outputs : found.inputs;
        auto it = std::find_if(list.begin(), list.end(), [&](auto& d) { return device->name == d.name; });
        if (it == list.end()) return why = "no audio device named " + device->name, false;
        id = it->id;
    }
    ma_device_config config =
        ma_device_config_init(!device || device->output ? ma_device_type_loopback : ma_device_type_capture);
    config.capture.pDeviceID = device ? &id : nullptr;  // nullptr: the default output
    config.capture.format = ma_format_f32;
    config.capture.channels = 1;  // miniaudio mixes down and resamples for us
    config.sampleRate = SAMPLE_RATE;
    config.dataCallback = Impl::on_data;
    config.wasapi.usage =
        ma_wasapi_usage_pro_audio;  // WASAPI only: MMCSS for the capture thread, steady under a game's load
    config.pUserData = impl_.get();
    ma_result r = ma_device_init(ctx, &config, &impl_->device);
    if (r != MA_SUCCESS) return why = std::string("can't open the device: ") + ma_result_description(r), false;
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
    std::this_thread::sleep_for(std::chrono::milliseconds(s_slow_ms));
    ma_device_uninit(&impl_->device);  // stops it and waits for the audio thread
    impl_->started = false;
}

bool Capture::running() const { return impl_->started; }

bool Capture::lost() const { return impl_->started && ma_device_get_state(&impl_->device) != ma_device_state_started; }

void Capture::lose_for_test() {
    if (impl_->started) ma_device_stop(&impl_->device);
}

std::string Capture::device_name() const {
    if (!impl_->started) return "";
    char name[256] = "";
    ma_device_get_name(&impl_->device, ma_device_type_capture, name, sizeof name, nullptr);
    return name;
}

std::vector<float> Capture::take(std::chrono::steady_clock::time_point* arrived) {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    if (arrived) *arrived = impl_->oldest;
    std::vector<float> out;
    out.swap(impl_->samples);
    return out;
}

}  // namespace rty::audio
