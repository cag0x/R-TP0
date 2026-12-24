/// @file
/// Implementation of rty/app/pipeline.h.
/// @ingroup app
#include "rty/app/pipeline.h"
#include <algorithm>
#include <filesystem>
#include <memory>
#include <utility>
#include "rty/core/audio_file.h"
#include "rty/core/glue.h"
#include "rty/core/utf8.h"

namespace rty::app {

bool Pipeline::start(models::Engine* engine, const audio::Device* device, const audio::CfarConfig& config,
                     std::string& why) {
    stop();
    why.clear();
    // Opened on the worker's thread (#178): Windows' audio service may take long. run() says how it goes.
    auto wish = capture_.want(device, sink());
    {
        std::lock_guard<std::mutex> lock(mutex_);
        wish_ = wish;
        default_output_ = !device;
        if (device) device_ = *device;
        engine_ = engine;
        config_ = config;
        clips_ = results_ = 0;
        waits_.clear();
        waits_next_ = 0;
        pace_ = {};  // another engine or model, perhaps
        last_update_ = {};
        waiting_ = false;
        ++run_;
        running_ = true;
    }
    if (!thread_.joinable()) thread_ = std::thread([this] { run(); });
    wake_.notify_all();
    return true;
}

void Pipeline::stop() {
    if (!running_) return;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        running_ = false;
        late_run_ = run_++;  // a clip in the engine now belongs to no run: its text is late
    }
    capture_.want_none();  // on_audio() isn't called any more; not with mutex_ held, which on_audio() takes
    std::lock_guard<std::mutex> lock(mutex_);
    // What was said before the stop is still transcribed, for the records, not the screen (#175)
    if (const audio::Clip* cut = detector_ ? detector_->growing() : nullptr) queue_.push_back(*cut);
    // shortcut: stopped again before they're done, the earlier run's clips go out under this one's glue and engine;
    // harmless with the same engine, and a model switch waits for them (wait_idle). Keep a list per run if it matters.
    for (auto& clip : queue_) late_.push_back(std::move(clip));
    late_engine_ = engine_;
    detector_.reset();  // the next start() hears new audio
    queue_.clear();
    growing_.reset();
    LOG_INFO(log_, "stopped%s", busy_ || !late_.empty() ? "; what was said before is still written down" : "");
    if (!late_.empty()) wake_.notify_one();
}

bool Pipeline::wait_idle(int ms) {
    std::unique_lock<std::mutex> lock(mutex_);
    auto idle = [this] { return quit_ || (!busy_ && late_.empty()); };  // quitting: late clips stay untold
    if (ms >= 0) return idle_.wait_for(lock, std::chrono::milliseconds(ms), idle);
    idle_.wait(lock, idle);
    return true;
}

Pipeline::~Pipeline() {
    stop();
    {
        std::lock_guard<std::mutex> lock(mutex_);
        quit_ = true;
    }
    wake_.notify_all();
    idle_.notify_all();
    if (thread_.joinable()) thread_.join();
}

void Pipeline::lose_device_for_test() { capture_.lose_for_test(); }

void Pipeline::set_config(const audio::CfarConfig& config) {
    std::lock_guard<std::mutex> lock(mutex_);
    config_ = config;
    config_changed_ = true;
}

void Pipeline::set_voice(audio::Detector* voice) {
    std::lock_guard<std::mutex> lock(mutex_);
    voice_ = voice;
    config_changed_ = true;
}

void Pipeline::note_wait(std::chrono::steady_clock::time_point arrived) {
    float ms = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - arrived).count();
    std::lock_guard<std::mutex> lock(mutex_);
    if (waits_.size() < 1000)
        waits_.push_back(ms);
    else
        waits_[waits_next_] = ms;
    waits_next_ = (waits_next_ + 1) % 1000;
}

/// A percentile of the waits, for state().
/// @param waits The waits, ms; reordered.
/// @param q The percentile, 0-100.
/// @return It, with one decimal and "ms", or "-" if there are none.
static std::string percentile(std::vector<float>& waits, int q) {
    if (waits.empty()) return "-";
    auto at = waits.begin() + (waits.size() - 1) * q / 100;
    std::nth_element(waits.begin(), at, waits.end());
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.1fms", *at);
    return buf;
}

std::string Pipeline::state() {
    std::lock_guard<std::mutex> lock(mutex_);
    char buf[200];
    std::snprintf(buf, sizeof buf,
                  "running=%d waiting=%d level=%.1fdB threshold=%.1fdB alarm=%d in_clip=%d clips=%lld results=%lld",
                  (int)running(), (int)(running() && waiting_), stats_.cut_db, stats_.threshold_db, (int)stats_.alarm,
                  (int)stats_.in_clip, clips_.load(), results_.load());
    std::vector<float> waits = waits_;
    return buf + (" wait_p50=" + percentile(waits, 50)) + " wait_p99=" + percentile(waits, 99);
}

std::string Pipeline::take_heard() {
    std::lock_guard<std::mutex> lock(mutex_);
    return std::exchange(heard_, std::string());
}

void Pipeline::post(std::unique_ptr<models::Result> result, unsigned long long run) {
    if (keep_) {  // quitting: the window is gone
        std::lock_guard<std::mutex> lock(kept_mutex_);
        if (result->flags & models::RESULT_FINAL) kept_.push_back(*result);
        return;
    }
    const bool partial = result->flags & models::RESULT_PARTIAL;
    // An empty partial takes back provisional text: only ours, so another source's (IPC `result`) stays
    if (partial && result->text.empty() && !provisional_.exchange(false)) return;
    provisional_ = partial && !result->text.empty();
    if (PostMessageW(notify_, message_, (WPARAM)run, (LPARAM)result.get())) result.release();
}

void Pipeline::post_waiting(const std::string& name, unsigned long long run) {
    post(std::make_unique<models::Result>(models::Result{"Waiting for " + name + "...", models::RESULT_PARTIAL}), run);
}

audio::Capture::Sink Pipeline::sink() {
    return [this](const float* samples, size_t count) { on_audio(samples, count); };
}

void Pipeline::on_audio(const float* samples, size_t count) {
    auto arrived = std::chrono::steady_clock::now();
    std::vector<audio::Clip> clips;
    bool wake = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!running_) return;  // a device opened before start() got this far
        if (!detector_ || config_changed_) {
            if (const audio::Clip* cut = detector_ ? detector_->growing() : nullptr) {  // what was said isn't lost
                queue_.push_back(*cut);
                growing_.reset();
                wake = true;
            }
            const bool by_voice = voice_ && config_.by_voice;
            detector_ = std::make_unique<audio::SpeechDetector>(config_, voice_, by_voice);
            config_changed_ = false;
            heard_s_ = tally_s_ = 0;
            LOG_DEBUG(log_, "detector (re)started, delay %d ms, speech found by %s", config_.delay_ms(),
                      by_voice ? "the voice model" : "loudness");
        }
        detector_->shorten(!pace_.live(config_.update_ms));
        detector_->feed(samples, count, clips);
        stats_ = detector_->stats();
        // One line a second on what was heard, so a log shows why speech was or wasn't found (#173).
        loudest_db_ = std::max(loudest_db_, stats_.cut_db);
        heard_s_ += (double)count / audio::SAMPLE_RATE;
        tally_s_ += (double)count / audio::SAMPLE_RATE;
        if (tally_s_ >= 1) {
            audio::Tally &loud = detector_->loud(), &voice = detector_->voice();
            LOG_DEBUG(log_, "at %.0f s: level %.0f dB, threshold %.0f dB, loud %d/%d, voice %d/%d (surest %.0f%%)%s",
                      heard_s_, loudest_db_, stats_.threshold_db, loud.yes, loud.cells, voice.yes, voice.cells,
                      voice.surest * 100, stats_.in_clip ? ", in a clip" : "");
            loud.clear(), voice.clear();
            tally_s_ = 0, loudest_db_ = -120;
        }
        for (auto& c : clips) queue_.push_back(std::move(c));
        if (!clips.empty()) growing_.reset();  // its end is here: the final text comes next
        const audio::Clip* growing = detector_->growing();
        if (growing && pace_.live(config_.update_ms) && !busy_ && queue_.empty() &&
            arrived - last_update_ >= std::chrono::duration<double, std::milli>(pace_.gap_ms(config_.update_ms))) {
            growing_ = std::make_unique<audio::Clip>(*growing);
            last_update_ = arrived;
            wake = true;
        }
        wake |= !clips.empty();
    }
    note_wait(arrived);
    if (wake) wake_.notify_one();
}

std::vector<models::Result> Pipeline::transcribe(models::Engine& engine, const audio::Clip& clip,
                                                 unsigned long long run) {
    auto start = std::chrono::steady_clock::now();
    std::vector<models::Result> results;
    engine.process(clip.samples.data(), clip.samples.size(), results);
    std::lock_guard<std::mutex> lock(mutex_);
    if (run_ != run) return results;  // it says nothing about the engine of the run going on now
    double took_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    LOG_DEBUG(log_, "the engine took %.0f ms for %.1f s", took_ms, clip.samples.size() / (double)audio::SAMPLE_RATE);
    const bool live = pace_.live(config_.update_ms);
    pace_.ran(took_ms);
    if (live && !pace_.live(config_.update_ms))
        LOG_INFO(log_, "text while talking stops, the engine is slow: %.0f ms for its last run", took_ms);
    if (!live && pace_.live(config_.update_ms))
        LOG_INFO(log_, "text while talking goes on, the engine is fast again: %.0f ms", took_ms);
    return results;
}

void Pipeline::update(const audio::Clip& clip, text::Gluer& glue, models::Engine& engine, unsigned long long run) {
    auto results = transcribe(engine, clip, run);
    auto r = std::make_unique<models::Result>(results.empty() ? models::Result() : results[0]);
    r->text = glue.preview(models::join_text(results), clip.overlapped);
    LOG_TRACE(log_, "clip so far, %.1f s: \"%s\"", clip.samples.size() / (double)audio::SAMPLE_RATE, r->text.c_str());
    r->flags = models::RESULT_PARTIAL;
    models::set_unsure(*r, glue.unsure(r->text));
    r->start_ms = clip.start_ms;
    r->end_ms = clip.start_ms + (long long)clip.samples.size() * 1000 / audio::SAMPLE_RATE;
    if (run_ == run) post(std::move(r), run);
}

void Pipeline::run() {
    // The run being served: a copy of its settings, since start() may set up the next one meanwhile.
    unsigned long long run = 0;
    bool default_output = true;
    audio::Device device;
    std::string name;
    models::Engine* engine = nullptr;
    text::Gluer glue;
    unsigned long long wish = 0;  // capture_'s wish for the run
    bool recording = false;       // as far as this thread knows
    int losses = 0;               // capture_'s losses it has told
    std::string last_why;         // the last reason opening failed, logged once
    for (;;) {
        std::deque<audio::Clip> clips;
        std::unique_ptr<audio::Clip> growing;
        bool late = false;  // clips of a stopped run
        {
            // The detector runs on the capture's thread (on_audio); clips wake this one, or a timeout to check the
            // device: every 500 ms, or 50 ms while it's missing.
            std::unique_lock<std::mutex> lock(mutex_);
            auto wake = [&] {
                return quit_ || !late_.empty() || (running_ && (run_ != run || !queue_.empty() || growing_));
            };
            if (running_)
                wake_.wait_for(lock, std::chrono::milliseconds(waiting_ ? 50 : 500), wake);
            else
                wake_.wait(lock, wake);
            if (quit_) return;
            late = !late_.empty();
            if (late) {  // a stopped run's last clips, before the next run's (#175)
                if (late_run_ != run) run = late_run_, engine = late_engine_, glue = text::Gluer();
                clips.swap(late_);
            } else if (!running_) {
                continue;
            } else if (run_ != run) {
                run = run_;
                default_output = default_output_;
                device = device_;
                name = default_output ? "the default output" : device.name;
                engine = engine_;
                glue = text::Gluer();
                wish = wish_;
                // After the stopped run's late text: a new stream, its times from 0 (a transcript places it anew)
                post(
                    std::make_unique<models::Result>(models::Result{"", models::RESULT_CLEAR | models::RESULT_RESTART}),
                    run);
                recording = false;
                losses = 0;
                last_why.clear();
            }
            if (!late) {
                clips.swap(queue_);
                growing = std::move(growing_);
            }
            busy_ = !clips.empty() || growing;
        }
        // How opening the device goes: capture_ opens it, and again when it fails or is lost.
        auto st = capture_.state();
        if (!late && run_ == run && st.wish == wish) {  // else the capture is another run's by now
            bool fails = !st.why.empty() || st.opening_ms > 1000 || st.losses != losses;
            if (st.losses != losses) {
                LOG_WARN(log_, "%s is gone: waiting for it", name.c_str());
                losses = st.losses;
                recording = false;
            } else if (!st.recording && !st.why.empty() && st.why != last_why) {  // once per reason
                LOG_WARN(log_, last_why.empty() ? "can't open %s (%s): waiting for it" : "%s still can't be opened: %s",
                         name.c_str(), st.why.c_str());
                last_why = st.why;
            } else if (!st.recording && st.opening_ms > 1000 && !waiting_) {
                LOG_WARN(log_, "opening %s takes long: waiting for it", name.c_str());
            }
            if (fails && !waiting_ && !(st.recording && recording)) {
                waiting_ = true;  // before the message: waiting() says how to draw it
                post_waiting(name, run);
            }
            if (st.recording && !recording) {
                recording = true;
                last_why.clear();
                if (waiting_) {
                    LOG_INFO(log_, "%s is back: listening again", name.c_str());
                    {
                        std::lock_guard<std::mutex> lock(mutex_);
                        detector_.reset();  // a gap in the audio: the detector starts over
                    }
                    post(std::make_unique<models::Result>(
                             models::Result{"", models::RESULT_CLEAR | models::RESULT_RESTART}),
                         run);  // a gap in the audio: the times start over
                    waiting_ = false;
                    glue = text::Gluer();
                } else {
                    LOG_INFO(log_, "listening to %s", st.name.c_str());
                }
            }
        }
        for (auto& clip : clips) {      // stopped meanwhile: its text is late, for the records (#175)
            if (run_ == run) ++clips_;  // the next run's count starts at 0
            if (log_.enabled(logging::Level::Trace)) {
                std::error_code ec;
                std::filesystem::create_directory(clip_dir_, ec);
                wchar_t name[32];
                swprintf(name, 32, L"\\clip-%03lld.wav", clips_.load() % 1000);
                using rty::narrow;
                std::string why;
                if (audio::write_wav(clip_dir_ + name, clip.samples, why))
                    LOG_TRACE(log_, "clip %lld saved to %s", clips_.load(), narrow(clip_dir_ + name).c_str());
                else
                    LOG_WARN(log_, "can't save clip %lld: %s", clips_.load(), why.c_str());
            }
            auto start = std::chrono::steady_clock::now();
            std::vector<models::Result> results = transcribe(*engine, clip, run);
            auto took = std::chrono::steady_clock::now() - start;
            std::string text = models::join_text(results);
            std::string glued = glue.add(text, clip.overlapped);
            for (auto& r : results)
                LOG_TRACE(log_, "  result %d..%d ms: \"%s\"", (int)r.start_ms, (int)r.end_ms, r.text.c_str());
            LOG_INFO(log_, "clip %lld at %.1f s, %.1f s long, speech %d ms, engine %d ms%s%s%s", clips_.load(),
                     clip.start_ms / 1000.0, clip.samples.size() / (double)audio::SAMPLE_RATE, clip.speech_ms,
                     (int)std::chrono::duration_cast<std::chrono::milliseconds>(took).count(),
                     clip.overlapped ? ", overlapped" : "", clip.talk_continues ? ", continues" : "",
                     glued.empty() ? ", wordless" : "");
            // What was heard only at trace: run.log must not keep a record of the user's calls (privacy).
            LOG_TRACE(log_, "clip %lld text: \"%s\"%s", clips_.load(), text.c_str(),
                      glued != text ? (" -> \"" + glued + "\"").c_str() : "");
            if (glued.empty()) {  // nothing after all: provisional text goes
                if (run_ == run)
                    post(std::make_unique<models::Result>(models::Result{"", models::RESULT_PARTIAL}), run);
                continue;
            }
            auto r = std::make_unique<models::Result>(results.empty() ? models::Result() : results[0]);
            r->text = glued;
            r->flags = models::RESULT_FINAL;
            r->start_ms = clip.start_ms;  // the engine's times count from the clip's start
            r->end_ms = clip.start_ms + (long long)clip.samples.size() * 1000 / audio::SAMPLE_RATE;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                if (run_ != run) {
                    r->flags |= models::RESULT_LATE;
                } else {
                    ++results_;
                    heard_ += (heard_.empty() ? "" : " ") + glued;
                }
            }
            post(std::move(r), run);
        }
        if (growing && run_ == run) update(*growing, glue, *engine, run);
        {
            std::lock_guard<std::mutex> lock(mutex_);
            busy_ = false;
        }
        idle_.notify_all();
    }
}

}  // namespace rty::app
