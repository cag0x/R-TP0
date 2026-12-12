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
    default_output_ = !device;
    if (device) device_ = *device;
    engine_ = engine;
    config_ = config;
    quit_ = false;
    clips_ = results_ = 0;
    waits_.clear();
    waiting_ = !capture_.start(device, why, sink());  // missing now: the thread waits for it
    if (waiting_)
        LOG_WARN(log_, "can't open %s (%s): waiting for it", device ? device->name.c_str() : "the default output",
                 why.c_str());
    thread_ = std::thread([this] { run(); });
    if (!waiting_) LOG_INFO(log_, "listening to %s", capture_.device_name().c_str());
    return true;
}

void Pipeline::stop() {
    if (!thread_.joinable()) return;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        quit_ = true;
    }
    wake_.notify_all();
    thread_.join();
    capture_.stop();
    std::lock_guard<std::mutex> lock(mutex_);
    detector_.reset();  // the next start() hears new audio
    queue_.clear();
    LOG_INFO(log_, "stopped");
}

void Pipeline::set_config(const audio::CfarConfig& config) {
    std::lock_guard<std::mutex> lock(mutex_);
    config_ = config;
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
                  (int)running(), (int)waiting_.load(), stats_.cut_db, stats_.threshold_db, (int)stats_.alarm,
                  (int)stats_.in_clip, clips_.load(), results_.load());
    std::vector<float> waits = waits_;
    return buf + (" wait_p50=" + percentile(waits, 50)) + " wait_p99=" + percentile(waits, 99);
}

std::string Pipeline::take_heard() {
    std::lock_guard<std::mutex> lock(mutex_);
    return std::exchange(heard_, std::string());
}

void Pipeline::post(const std::string& text, uint32_t flags) {
    auto* r = new models::Result{text, flags};
    if (!PostMessageW(notify_, message_, 0, (LPARAM)r)) delete r;
}

audio::Capture::Sink Pipeline::sink() {
    return [this](const float* samples, size_t count) { on_audio(samples, count); };
}

void Pipeline::on_audio(const float* samples, size_t count) {
    auto arrived = std::chrono::steady_clock::now();
    std::vector<audio::Clip> clips;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!detector_ || config_changed_) {
            detector_ = std::make_unique<audio::SpeechDetector>(config_);
            config_changed_ = false;
            LOG_DEBUG(log_, "detector (re)started, delay %d ms", config_.delay_ms());
        }
        detector_->feed(samples, count, clips);
        stats_ = detector_->stats();
        for (auto& c : clips) queue_.push_back(std::move(c));
    }
    note_wait(arrived);
    if (!clips.empty()) wake_.notify_one();
}

void Pipeline::run() {
    text::Gluer glue;
    std::string name = default_output_ ? "the default output" : device_.name;
    if (waiting_) post("Waiting for " + name + "...", models::RESULT_PARTIAL);
    DWORD last_try = GetTickCount();
    std::string last_why;  // the last reason a retry failed, logged once
    while (!quit_) {
        // The device went away (unplugged, disabled): wait for it, trying every 500 ms, then carry on.
        if (!waiting_ && capture_.lost()) {
            LOG_WARN(log_, "%s is gone: waiting for it", name.c_str());
            post("Waiting for " + name + "...", models::RESULT_PARTIAL);
            waiting_ = true;
        }
        if (waiting_) {
            std::string why;
            if (GetTickCount() - last_try >= 500) {
                last_try = GetTickCount();
                {
                    std::lock_guard<std::mutex> lock(mutex_);
                    detector_.reset();  // a gap in the audio: the detector starts over
                }
                if (capture_.start(default_output_ ? nullptr : &device_, why, sink())) {
                    LOG_INFO(log_, "%s is back: listening again", name.c_str());
                    post("", models::RESULT_CLEAR);
                    waiting_ = false;
                    glue = text::Gluer();
                    last_why.clear();
                } else if (why != last_why) {  // once per reason, not every 500 ms
                    LOG_WARN(log_, "%s still can't be opened: %s", name.c_str(), why.c_str());
                    last_why = why;
                }
            }
            Sleep(50);
            continue;
        }
        std::deque<audio::Clip> clips;
        {
            // The detector runs on the capture's thread (on_audio); clips wake this one, or every 500 ms to check
            // the device.
            std::unique_lock<std::mutex> lock(mutex_);
            wake_.wait_for(lock, std::chrono::milliseconds(500), [this] { return quit_ || !queue_.empty(); });
            clips.swap(queue_);
        }
        for (auto& clip : clips) {
            ++clips_;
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
            std::vector<models::Result> results;
            engine_->process(clip.samples.data(), clip.samples.size(), results);  // the engine keeps one job at a time
            std::string text = models::join_text(results);
            std::string glued = glue.add(text, clip.overlapped);
            for (auto& r : results)
                LOG_TRACE(log_, "  result %d..%d ms: \"%s\"", (int)r.start_ms, (int)r.end_ms, r.text.c_str());
            LOG_INFO(log_, "clip %lld at %.1f s, %.1f s long, speech %d ms%s%s", clips_.load(), clip.start_ms / 1000.0,
                     clip.samples.size() / (double)audio::SAMPLE_RATE, clip.speech_ms,
                     clip.overlapped ? ", overlapped" : "", clip.talk_continues ? ", continues" : "");
            // What was heard only at trace: run.log must not keep a record of the user's calls (privacy).
            LOG_TRACE(log_, "clip %lld text: \"%s\"%s", clips_.load(), text.c_str(),
                      glued != text ? (" -> \"" + glued + "\"").c_str() : "");
            if (glued.empty()) continue;
            auto* r = new models::Result(results.empty() ? models::Result() : results[0]);
            r->text = glued;
            r->flags = models::RESULT_FINAL;
            r->start_ms = clip.start_ms;
            ++results_;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                heard_ += (heard_.empty() ? "" : " ") + glued;
            }
            if (!PostMessageW(notify_, message_, 0, (LPARAM)r)) delete r;
        }
    }
}

}  // namespace rty::app
