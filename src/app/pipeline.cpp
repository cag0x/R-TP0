#include "app/pipeline.h"
#include <memory>
#include <utility>
#include "core/audio_file.h"
#include "core/glue.h"
#include "core/utf8.h"

namespace rty::app {

bool Pipeline::start(models::Engine* engine, const audio::Device* device, const audio::CfarConfig& config,
                     std::string& why) {
    stop();
    if (!capture_.start(device, why)) return false;
    engine_ = engine;
    config_ = config;
    quit_ = false;
    clips_ = results_ = 0;
    thread_ = std::thread([this] { run(); });
    LOG_INFO(log_, "listening to %s", capture_.device_name().c_str());
    return true;
}

void Pipeline::stop() {
    if (!thread_.joinable()) return;
    quit_ = true;
    thread_.join();
    capture_.stop();
    LOG_INFO(log_, "stopped");
}

void Pipeline::set_config(const audio::CfarConfig& config) {
    std::lock_guard<std::mutex> lock(mutex_);
    config_ = config;
    config_changed_ = true;
}

std::string Pipeline::state() {
    std::lock_guard<std::mutex> lock(mutex_);
    char buf[200];
    std::snprintf(buf, sizeof buf, "running=%d level=%.1fdB threshold=%.1fdB alarm=%d in_clip=%d clips=%lld results=%lld",
                  (int)running(), stats_.cut_db, stats_.threshold_db, (int)stats_.alarm, (int)stats_.in_clip,
                  clips_.load(), results_.load());
    return buf;
}

std::string Pipeline::take_heard() {
    std::lock_guard<std::mutex> lock(mutex_);
    return std::exchange(heard_, std::string());
}

void Pipeline::run() {
    std::unique_ptr<audio::SpeechDetector> detector;
    text::Gluer glue;
    while (!quit_) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (!detector || config_changed_) {
                detector = std::make_unique<audio::SpeechDetector>(config_);
                config_changed_ = false;
                LOG_DEBUG(log_, "detector (re)started, delay %d ms", config_.delay_ms());
            }
        }
        std::vector<float> samples = capture_.take();
        std::vector<audio::Clip> clips;
        if (!samples.empty()) detector->feed(samples.data(), samples.size(), clips);
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stats_ = detector->stats();
        }
        for (auto& clip : clips) {
            ++clips_;
            if (log_.enabled(logging::Level::Trace)) {
                CreateDirectoryW(clip_dir_.c_str(), nullptr);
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
            LOG_INFO(log_, "clip %lld at %.1f s, %.1f s long, speech %d ms%s%s: \"%s\"%s", clips_.load(), clip.start_ms / 1000.0,
                     clip.samples.size() / (double)audio::SAMPLE_RATE, clip.speech_ms, clip.overlapped ? ", overlapped" : "",
                     clip.talk_continues ? ", continues" : "", text.c_str(),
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
        Sleep(50);
    }
}

}  // namespace rty::app
