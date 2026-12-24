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
#include <vector>
#include "rty/core/audio_capture.h"
#include "rty/core/capture_worker.h"
#include "rty/core/cfar.h"
#include "rty/core/glue.h"
#include "rty/core/logging.h"
#include "rty/models/engine.h"

namespace rty::app {

/// @addtogroup app
/// @{

/// Live: loopback capture -> CFAR speech detection -> engine -> overlap glue. The detector runs on the capture's
/// thread as the audio arrives, never stalled by the engine; its clips queue for the pipeline's own thread, which runs
/// the engine and the glue. Each result is posted to `notify` as `message` with a new models::Result* in lParam, which
/// the receiver deletes, and its run in wParam: the receiver drops it unless is_current() or it is RESULT_LATE. An
/// engine can't be interrupted, so stop() doesn't wait for a clip in it: the thread outlives the run, finishes the
/// stopped run's clips as late text (#175), and the next run's clips wait until the engine is free. start(), stop() and
/// is_current() are for one thread, the UI's.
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
    /// Stops it and waits for the engine to finish its clip.
    ~Pipeline();
    Pipeline(const Pipeline&) = delete;
    Pipeline& operator=(const Pipeline&) = delete;

    /// Starts listening, stopping first if it runs. Returns at once: the device is opened on a thread of its own. If it
    /// is missing (unplugged, disabled), takes longer than a second to open, or goes away later, the pipeline waits for
    /// it, says so on the subtitle, and continues by itself when it's back.
    /// @param engine The engine, with its model loaded; it must outlive the pipeline, or wait_idle() after stop().
    /// @param device The device, or nullptr for the default output.
    /// @param config The speech detection settings.
    /// @param why Cleared: the log says why the device can't be opened, once it's tried.
    /// @return True: it runs, or waits for the device.
    bool start(models::Engine* engine, const audio::Device* device, const audio::CfarConfig& config, std::string& why);
    /// Stops listening, at once. What was said before is still transcribed, the clip in the engine, the queued ones and
    /// the one being made, and posted as RESULT_FINAL | RESULT_LATE: for records, not the screen (#175). Nothing if it
    /// isn't running.
    void stop();
    /// Waits until the engine isn't transcribing, the stopped run's late clips included. After stop() it then stays
    /// idle until the next start(): for loading a model or unloading the plugin. Any thread.
    /// @param ms For how long at most; -1: as long as it takes.
    /// @return False if it's still busy.
    bool wait_idle(int ms = -1);
    /// From now on final results are kept, not posted: at quit the window is gone, and what was said before still goes
    /// to the records (#175). Any thread.
    void keep_results() { keep_ = true; }
    /// The results kept since keep_results(), handed over.
    /// @return Them, oldest first.
    std::vector<models::Result> take_kept() {
        std::lock_guard<std::mutex> lock(kept_mutex_);
        return std::move(kept_);
    }
    /// Whether a posted result is from the run going on now, not from one stopped since.
    /// @param run The message's wParam.
    /// @return True if it's to be shown.
    bool is_current(WPARAM run) const { return running_ && run == run_; }
    /// Whether it runs (or waits for its device).
    /// @return True between start() and stop().
    bool running() const { return running_; }
    /// Whether it waits for its device: the provisional text is then its "Waiting for <device>...", not words heard.
    /// @return True until the device is back.
    bool waiting() const { return running_ && waiting_; }
    /// New speech detection settings; they take effect at the next audio block (the detector restarts).
    /// @param config The settings.
    void set_config(const audio::CfarConfig& config);
    /// The voice detector that decides what is speech while config.by_voice is on; it takes effect like set_config.
    /// @param voice A detector plugin's object, or nullptr for loudness alone; not owned, must outlive the pipeline's
    ///              last audio (stop()).
    void set_voice(audio::Detector* voice);
    /// For IPC: how listening goes.
    /// @return running, waiting, the detector's level, threshold and alarm, in_clip, the clip and result counts, and
    /// wait_p50 / wait_p99: how long audio waited, from its arrival until the detector was done with it (ms, the last
    /// 1000 feeds; "-" before any).
    std::string state();
    /// For IPC: the text shown since the last call.
    /// @return The text, and it's forgotten.
    std::string take_heard();
    /// IPC `live lose`: as if the device was unplugged.
    void lose_device_for_test();
    /// IPC `live feed`: as if the device had played this.
    /// @param samples 16 kHz mono samples.
    /// @param count How many.
    void hear_for_test(const float* samples, size_t count) { on_audio(samples, count); }

private:
    /// The capture's sink: on_audio().
    /// @return It.
    audio::Capture::Sink sink();
    /// On the capture's thread: feeds the detector and queues its clips for run().
    /// @param samples The audio that arrived.
    /// @param count How many samples.
    void on_audio(const float* samples, size_t count);
    /// The thread, for every run: transcribes the queued clips and posts them; waits for a lost device and reopens it.
    void run();
    /// Posts a result to the window.
    /// @param result The result.
    /// @param run The run it's from.
    void post(std::unique_ptr<models::Result> result, unsigned long long run);
    /// On the thread: what a clip's text is so far, posted as provisional (RESULT_PARTIAL).
    /// @param clip The clip being made.
    /// @param glue The run's glue; not changed.
    /// @param engine The run's engine.
    /// @param run The run it's from.
    void update(const audio::Clip& clip, text::Gluer& glue, models::Engine& engine, unsigned long long run);
    /// Runs the engine and notes its time.
    /// @param engine The engine.
    /// @param clip What it hears.
    /// @param run The run it belongs to.
    /// @return Its results.
    std::vector<models::Result> transcribe(models::Engine& engine, const audio::Clip& clip, unsigned long long run);
    /// Posts the subtitle line "Waiting for <device>...".
    /// @param name The device.
    /// @param run The run it's from.
    void post_waiting(const std::string& name, unsigned long long run);
    /// Notes how long audio waited for the detector, for state().
    /// @param arrived When the audio arrived.
    void note_wait(std::chrono::steady_clock::time_point arrived);

    logging::Logger log_;                     ///< the pipeline's logger
    HWND notify_;                             ///< the window results are posted to
    UINT message_;                            ///< the message they're posted as
    std::wstring clip_dir_;                   ///< where clips are saved at trace level
    audio::CaptureWorker capture_;            ///< opens and records the device, on a thread of its own
    unsigned long long wish_ = 0;             ///< capture_'s wish for run_; changed with mutex_ held
    models::Engine* engine_ = nullptr;        ///< the engine, not owned
    audio::Device device_;                    ///< the device listened to, unless default_output_
    bool default_output_ = true;              ///< device_ unused: the default output
    std::atomic<bool> waiting_{false};        ///< for the device to come back
    std::thread thread_;                      ///< runs run(), from the first start() on
    std::atomic<bool> running_{false};        ///< between start() and stop(); changed with mutex_ held
    std::atomic<unsigned long long> run_{0};  ///< counts up at each start() and stop(); changed with mutex_ held
    bool quit_ = false;                       ///< asks the thread to end
    bool busy_ = false;                       ///< the thread has clips for the engine
    std::mutex mutex_;              ///< guards everything the UI's, the capture's and the pipeline's thread share
    std::condition_variable wake_;  ///< wakes run(): clips queued, one due for an update, a new run, or quit
    std::condition_variable idle_;  ///< wakes wait_idle()
    std::unique_ptr<audio::SpeechDetector> detector_;  ///< fed by on_audio(); null: made from config_ on the next audio
    std::deque<audio::Clip> queue_;                    ///< clips detected, not transcribed yet
    std::unique_ptr<audio::Clip> growing_;             ///< the clip being made, due for provisional text; or null
    std::deque<audio::Clip> late_;                     ///< a stopped run's clips, still to transcribe (#175)
    unsigned long long late_run_ = 0;                  ///< the run they're from
    models::Engine* late_engine_ = nullptr;            ///< its engine, not owned
    std::chrono::steady_clock::time_point last_update_;  ///< when a growing clip was last taken
    audio::Pace pace_;                                   ///< whether the engine is fast enough for growing clips
    audio::CfarConfig config_;                           ///< the speech detection settings
    bool config_changed_ = false;                        ///< set_config was called; the thread restarts the detector
    audio::Detector* voice_ = nullptr;                   ///< set_voice()'s detector, not owned
    double heard_s_ = 0;                                 ///< audio fed to the detector since it (re)started, s
    double tally_s_ = 0;                                 ///< of which since the log's last line about it
    double loudest_db_ = -120;                           ///< the loudest cell since then
    audio::CfarStats stats_;                             ///< the detector's stats, for state()
    std::string heard_;                                  ///< the text shown since take_heard() last ran
    std::vector<float> waits_;                           ///< the last 1000 note_wait()s, ms; a ring
    size_t waits_next_ = 0;                              ///< where the next one goes in waits_
    std::atomic<long long> clips_{0};                    ///< clips detected since start()
    std::atomic<long long> results_{0};                  ///< results posted since start()
    std::atomic<bool> provisional_{false};               ///< the last result posted was non-empty provisional text
    std::atomic<bool> keep_{false};                      ///< keep_results() was called
    std::mutex kept_mutex_;                              ///< guards kept_
    std::vector<models::Result> kept_;                   ///< final results kept since then
};

/// @}

}  // namespace rty::app
