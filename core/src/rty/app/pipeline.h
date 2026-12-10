#pragma once
/// @file
/// The live pipeline: what the app runs while Listening is on.
#include <windows.h>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include "rty/core/audio_capture.h"
#include "rty/core/cfar.h"
#include "rty/core/logging.h"
#include "rty/models/engine.h"

namespace rty::app {

/// @addtogroup app
/// @{

/// Live: loopback capture -> CFAR speech detection -> engine -> overlap glue. The detector runs on the capture's
/// thread as the audio arrives, never stalled by the engine; its clips queue for the pipeline's own thread, which runs
/// the engine and the glue. Each result is posted to `notify` as `message` with a new models::Result* in lParam, which
/// the receiver deletes.
class Pipeline {
public:
    /// Makes a stopped pipeline.
    /// @param notify The window results are posted to.
    /// @param message The message they're posted as.
    /// @param parent The logger this one derives from.
    /// @param clip_dir At trace level each clip is saved there as clip-NNN.wav (NNN wraps at 1000), for replaying
    /// with `transcribe`.
    Pipeline(HWND notify, UINT message, const logging::Logger& parent, std::wstring clip_dir)
        : log_("Pipeline", parent), notify_(notify), message_(message), clip_dir_(std::move(clip_dir)) {}
    /// Stops it.
    ~Pipeline() { stop(); }
    Pipeline(const Pipeline&) = delete;
    Pipeline& operator=(const Pipeline&) = delete;

    /// Starts listening, stopping first if it runs. If the device is missing (unplugged, disabled), or goes away
    /// later, the pipeline waits for it, says so on the subtitle, and continues by itself when it's back.
    /// @param engine The engine, with its model loaded; it must outlive the pipeline's run.
    /// @param device The device, or nullptr for the default output.
    /// @param config The speech detection settings.
    /// @param why Why the device can't be opened now, when the pipeline starts by waiting for it.
    /// @return True: it runs, or waits for the device.
    bool start(models::Engine* engine, const audio::Device* device, const audio::CfarConfig& config, std::string& why);
    /// Stops listening and joins the thread; nothing if it isn't running.
    void stop();
    /// Whether it runs (or waits for its device).
    /// @return True if the thread is up.
    bool running() const { return thread_.joinable(); }
    /// New speech detection settings; they take effect at the next audio block (the detector restarts).
    /// @param config The settings.
    void set_config(const audio::CfarConfig& config);
    /// For IPC: how listening goes.
    /// @return running, waiting, the detector's level, threshold and alarm, in_clip, the clip and result counts, and
    /// wait_p50 / wait_p99: how long audio waited, from its arrival until the detector was done with it (ms, the last
    /// 1000 feeds; "-" before any).
    std::string state();
    /// For IPC: the text shown since the last call.
    /// @return The text, and it's forgotten.
    std::string take_heard();
    /// IPC `live lose`: as if the device was unplugged.
    void lose_device_for_test() { capture_.lose_for_test(); }

private:
    /// The capture's sink: on_audio().
    /// @return It.
    audio::Capture::Sink sink();
    /// On the capture's thread: feeds the detector and queues its clips for run().
    /// @param samples The audio that arrived.
    /// @param count How many samples.
    void on_audio(const float* samples, size_t count);
    /// The thread: transcribes the queued clips and posts them; waits for a lost device and reopens it.
    void run();
    /// Posts a subtitle line of the pipeline's own, such as "Waiting for <device>...".
    /// @param text The line.
    /// @param flags models::Result flags.
    void post(const std::string& text, uint32_t flags);
    /// Notes how long audio waited for the detector, for state().
    /// @param arrived When the audio arrived.
    void note_wait(std::chrono::steady_clock::time_point arrived);

    logging::Logger log_;               ///< the pipeline's logger
    HWND notify_;                       ///< the window results are posted to
    UINT message_;                      ///< the message they're posted as
    std::wstring clip_dir_;             ///< where clips are saved at trace level
    audio::Capture capture_;            ///< the audio capture
    models::Engine* engine_ = nullptr;  ///< the engine, not owned
    audio::Device device_;              ///< the device listened to, unless default_output_
    bool default_output_ = true;        ///< device_ unused: the default output
    std::atomic<bool> waiting_{false};  ///< for the device to come back
    std::thread thread_;                ///< runs run()
    std::atomic<bool> quit_{false};     ///< asks the thread to end
    std::mutex mutex_;                  ///< guards config_, config_changed_, detector_, queue_, stats_, heard_, waits_
    std::condition_variable wake_;      ///< wakes run(): clips queued, or quit
    std::unique_ptr<audio::SpeechDetector> detector_;  ///< fed by on_audio(); null: made from config_ on the next audio
    std::deque<audio::Clip> queue_;                    ///< clips detected, not transcribed yet
    audio::CfarConfig config_;                         ///< the speech detection settings
    bool config_changed_ = false;                      ///< set_config was called; the thread restarts the detector
    audio::CfarStats stats_;                           ///< the detector's stats, for state()
    std::string heard_;                                ///< the text shown since take_heard() last ran
    std::vector<float> waits_;                         ///< the last 1000 note_wait()s, ms; a ring
    size_t waits_next_ = 0;                            ///< where the next one goes in waits_
    std::atomic<long long> clips_{0};                  ///< clips detected since start()
    std::atomic<long long> results_{0};                ///< results posted since start()
};

/// @}

}  // namespace rty::app
