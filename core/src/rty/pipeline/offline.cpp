/// @file
/// Implementation of rty/pipeline/offline.h.
/// @ingroup host
#include "rty/pipeline/offline.h"
#include <algorithm>
#include <chrono>
#include "rty/core/audio_file.h"
#include "rty/core/glue.h"

namespace rty::pipeline {

std::string OfflineRun::text() const {
    std::string out;
    for (auto& c : clips)
        if (!c.glued.empty()) out += (out.empty() ? "" : " ") + c.glued;
    return out;
}

OfflineRun run_offline(const std::vector<float>& samples, const audio::CfarConfig& config, models::Engine& engine,
                       const std::vector<float>* engine_audio, std::vector<audio::Detector*> detectors,
                       audio::Denoiser* denoiser, bool denoise_clips) {
    using clock = std::chrono::steady_clock;
    const double ms_per_sample = 1000.0 / audio::SAMPLE_RATE;
    OfflineRun run;
    run.audio_ms = samples.size() * ms_per_sample;
    std::vector<float> audio = samples;
    audio::CfarDetector cfar(config);
    cfar.set_trace(&run.cells);
    if (detectors.empty()) detectors.push_back(nullptr);
    bool plugins = false;
    for (auto*& d : detectors) {
        plugins |= d != nullptr;
        if (!d) d = &cfar;
    }
    // shortcut: a plugin detector's look-ahead isn't known; 1 s more covers the ones we have, ask them if one needs
    // more.
    int tail_ms = config.delay_ms() + config.post_ms + 2 * config.cell_ms + (plugins || denoiser ? 1000 : 0);
    if (denoiser) tail_ms += (int)(denoiser->delay_samples() * 1000 / audio::SAMPLE_RATE);
    audio.resize(samples.size() + (size_t)tail_ms * audio::SAMPLE_RATE / 1000);
    audio::Chain detector(config, detectors, denoiser, denoise_clips);
    trace::Recorder marks;
    text::Gluer glue;
    std::string committed;  // the glued finals so far
    double now = 0;
    double last_update = -1e9;  // the growing clip's, as in app::Pipeline
    audio::Pace pace;
    // The engine's audio for a clip: the same span of the other audio; past its end (the added silence), zeros.
    auto for_engine = [&](const audio::Clip& c) {
        std::vector<float> out = c.samples;
        size_t from = (size_t)c.start_ms * audio::SAMPLE_RATE / 1000;
        for (size_t i = 0; engine_audio && i < out.size(); ++i)
            out[i] = from + i < engine_audio->size() ? (*engine_audio)[from + i] : 0.0f;
        return out;
    };
    const size_t block = audio::SAMPLE_RATE / 20;  // 50 ms, as the live loop takes it
    for (size_t at = 0; at < audio.size(); at += block) {
        size_t n = std::min(block, audio.size() - at);
        now = std::max(now, (at + n) * ms_per_sample);  // idle until this block has arrived
        std::vector<audio::Clip> clips;
        {
            trace::Scope scope(&marks, 0);
            detector.shorten(!pace.live(config.update_ms));
            detector.feed(audio.data() + at, n, clips);
        }
        for (auto& c : clips) {
            c.samples = for_engine(c);
            auto t0 = clock::now();
            std::vector<models::Result> results;
            {
                trace::Scope scope(&marks, (double)c.start_ms);  // the engine's marks count from its clip
                engine.process(c.samples.data(), c.samples.size(), results);
            }
            ClipRun r;
            r.compute_ms = std::chrono::duration<double, std::milli>(clock::now() - t0).count();
            now += r.compute_ms;
            run.compute_ms += r.compute_ms;
            pace.ran(r.compute_ms);
            r.start_ms = c.start_ms;
            r.end_ms = c.start_ms + (long long)(c.samples.size() * ms_per_sample);
            r.speech_end_ms = c.speech_end_ms;
            r.speech_ms = c.speech_ms;
            r.overlapped = c.overlapped;
            r.continues = c.talk_continues;
            r.emit_ms = now;
            for (auto& x : results) {
                std::string& to = x.flags & models::RESULT_PARTIAL ? r.partial : r.text;
                to += (to.empty() ? "" : " ") + x.text;
            }
            r.glued = glue.add(r.text, c.overlapped);
            if (!r.glued.empty()) committed += (committed.empty() ? "" : " ") + r.glued;
            std::string shown = committed + (committed.empty() || r.partial.empty() ? "" : " ") + r.partial;
            if (run.timeline.empty() ? !shown.empty() : shown != run.timeline.back().text)
                run.timeline.push_back({now, shown});
            run.clips.push_back(std::move(r));
        }
        const double heard = (at + n) * ms_per_sample;
        const audio::Clip* c = pace.live(config.update_ms) ? detector.growing() : nullptr;
        // Only when caught up: behind, the audio that already came goes first, and may end the clip.
        if (!c || heard < last_update + pace.gap_ms(config.update_ms) || now > heard + block * ms_per_sample) continue;
        auto so_far = for_engine(*c);
        auto t0 = clock::now();
        std::vector<models::Result> results;
        engine.process(so_far.data(), so_far.size(), results);
        const double took = std::chrono::duration<double, std::milli>(clock::now() - t0).count();
        pace.ran(took);
        now += took;
        run.compute_ms += took;
        last_update = heard;
        std::string text = glue.preview(models::join_text(results), c->overlapped);
        run.updates.push_back({now, c->start_ms, text, glue.unsure(text)});
        std::string shown = committed + (committed.empty() || text.empty() ? "" : " ") + text;
        if (run.timeline.empty() ? !shown.empty() : shown != run.timeline.back().text)
            run.timeline.push_back({now, shown});
    }
    run.stats = cfar.stats();
    run.stats.in_clip = detector.in_clip();
    run.marks = marks.take();
    run.cells.resize(std::min(run.cells.size(), (size_t)(run.audio_ms / config.cell_ms)));  // not the added silence
    return run;
}

OfflineRun run_whole(const std::vector<float>& samples, models::Engine& engine) {
    OfflineRun run;
    run.audio_ms = samples.size() * 1000.0 / audio::SAMPLE_RATE;
    trace::Recorder marks;
    std::vector<models::Result> results;
    auto t0 = std::chrono::steady_clock::now();
    {
        trace::Scope scope(&marks, 0);
        engine.process(samples.data(), samples.size(), results);
    }
    ClipRun r;
    r.compute_ms = run.compute_ms =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    r.end_ms = r.speech_end_ms = (long long)run.audio_ms;
    r.speech_ms = (int)run.audio_ms;
    r.emit_ms = run.audio_ms + r.compute_ms;
    for (auto& x : results) {
        std::string& to = x.flags & models::RESULT_PARTIAL ? r.partial : r.text;
        to += (to.empty() ? "" : " ") + x.text;
    }
    r.glued = r.text;
    if (!r.text.empty()) run.timeline.push_back({r.emit_ms, r.text});
    run.clips.push_back(std::move(r));
    run.marks = marks.take();
    return run;
}

}  // namespace rty::pipeline
