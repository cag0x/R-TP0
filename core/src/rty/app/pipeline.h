#pragma once
#include <windows.h>
#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include "rty/core/audio_capture.h"
#include "rty/core/cfar.h"
#include "rty/core/logging.h"
#include "rty/models/engine.h"

namespace rty::app {

// Live: loopback capture -> CFAR speech detection -> engine -> overlap glue, on its own thread. Each result is
// posted to `notify` as `message` with a new models::Result* in lParam, which the receiver deletes.
class Pipeline {
public:
    // At trace level each clip is saved as clip_dir\\clip-NNN.wav (NNN wraps at 1000) for replaying with `transcribe`.
    Pipeline(HWND notify, UINT message, const logging::Logger& parent, std::wstring clip_dir)
        : log_("Pipeline", parent), notify_(notify), message_(message), clip_dir_(std::move(clip_dir)) {}
    ~Pipeline() { stop(); }
    Pipeline(const Pipeline&) = delete;
    Pipeline& operator=(const Pipeline&) = delete;

    // device: nullptr for the default output. If the device is missing (unplugged, disabled), or goes away later,
    // the pipeline waits for it, says so on the subtitle, and continues by itself when it's back.
    bool start(models::Engine* engine, const audio::Device* device, const audio::CfarConfig& config, std::string& why);
    void stop();
    bool running() const { return thread_.joinable(); }
    void set_config(const audio::CfarConfig& config);  // takes effect at the next audio block (detector restarts)
    std::string state();                               // for IPC: device, detector stats, clips, results
    std::string take_heard();                          // for IPC: the text shown since the last call
    void lose_device_for_test() { capture_.lose_for_test(); }  // IPC `live lose`: as if the device was unplugged

private:
    void run();
    void post(const std::string& text, uint32_t flags);  // a subtitle line of the pipeline's own

    logging::Logger log_;
    HWND notify_;
    UINT message_;
    std::wstring clip_dir_;
    audio::Capture capture_;
    models::Engine* engine_ = nullptr;
    audio::Device device_;
    bool default_output_ = true;        // device_ unused: the default output
    std::atomic<bool> waiting_{false};  // for the device to come back
    std::thread thread_;
    std::atomic<bool> quit_{false};
    std::mutex mutex_;  // guards config_, config_changed_, stats_, heard_
    audio::CfarConfig config_;
    bool config_changed_ = false;
    audio::CfarStats stats_;
    std::string heard_;
    std::atomic<long long> clips_{0}, results_{0};
};

}  // namespace rty::app
