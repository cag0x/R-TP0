#include "rty/app/pipeline_commands.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <memory>
#include "rty/app/plugin_commands.h"
#include "rty/core/audio_file.h"
#include "rty/core/audio_play.h"
#include "rty/core/logging.h"
#include "rty/core/utf8.h"
#include "rty/pipeline/offline.h"

namespace rty::app {

namespace {

const logging::Logger g_log("App");  ///< as main's, so these commands' lines read as before // not shown

/// IPC `result <flags> <text>`: sends a result to the outputs as an engine would.
/// @param router The outputs.
/// @param arg `<flags> [text]`; flags are partial, final, clear, paragraph joined by '+', e.g. final+paragraph, and
/// sure=<0-1> sets its certainty (Result::confidence), e.g. partial+sure=0.3.
/// @return The IPC reply, or USAGE.
std::string result_command(outputs::Router& router, const std::string& arg) {
    size_t sp = arg.find(' ');
    std::string flags = arg.substr(0, sp);
    models::Result r;
    r.text = sp == std::string::npos ? "" : arg.substr(sp + 1);
    for (size_t start = 0; start <= flags.size();) {
        size_t end = flags.find('+', start);
        std::string f = flags.substr(start, end - start);
        if (f == "partial")
            r.flags |= models::RESULT_PARTIAL;
        else if (f == "final")
            r.flags |= models::RESULT_FINAL;
        else if (f == "clear")
            r.flags |= models::RESULT_CLEAR;
        else if (f == "paragraph")
            r.flags |= models::RESULT_NEW_PARAGRAPH;
        else if (f == "late")
            r.flags |= models::RESULT_LATE;
        else if (f == "restart")
            r.flags |= models::RESULT_RESTART;
        else if (f.rfind("sure=", 0) == 0 && f.size() > 5) {
            char* end = nullptr;
            double v = std::strtod(f.c_str() + 5, &end);
            if (*end || !(v >= 0 && v <= 1)) return commands::USAGE;
            r.confidence = (float)v;
        } else
            return commands::USAGE;
        if (end == std::string::npos) break;
        start = end + 1;
    }
    router.send(r);
    return "ok";
}

/// IPC `detect <engine> <audio file>`: the live pipeline's speech detection and transcription, over a file.
/// @param s Main's.
/// @param arg `<engine> <audio file>`.
/// @return The IPC reply: the counts, then ` | ` and each clip's time, length and text; or USAGE.
std::string detect_command(const PipelineState& s, const std::string& arg) {
    size_t sp = arg.find(' ');
    auto* engine = instance(s.engines, arg.substr(0, sp));
    if (!engine || sp == std::string::npos) return commands::USAGE;
    std::vector<float> samples;
    std::string why;
    if (!audio::read_file(widen(arg.substr(sp + 1)), samples, why)) return "err " + why;
    audio::CfarConfig config = s.listen();
    std::vector<audio::Detector*> detectors;  // empty: the CFAR; the voice model only while listening doesn't use it
    if (config.by_voice && s.voice_detector() && !s.pipeline->running()) detectors = {s.voice_detector()};
    auto run = pipeline::run_offline(samples, config, *engine, nullptr, detectors);
    char head[160];
    std::snprintf(head, sizeof head, "ok clips=%zu alarm_cells=%lld/%lld delay=%dms", run.clips.size(),
                  run.stats.alarms, run.stats.cells, config.delay_ms());
    std::string out = head;
    for (auto& c : run.clips) {
        char at[96];
        std::snprintf(at, sizeof at, " | %.1fs +%.1fs speech=%dms%s:", c.start_ms / 1000.0,
                      (c.end_ms - c.start_ms) / 1000.0, c.speech_ms, c.continues ? " cont" : "");
        out += at + (c.text.empty() ? "" : " " + c.text);
        LOG_INFO(g_log, "detect%s", at);
    }
    return out;
}

/// IPC `live start <engine>`, `live stop`, `live state`, `live heard`...: docs/pages/ipc.md
/// @param s Main's.
/// @param arg What follows `live`.
/// @return The IPC reply, or USAGE.
std::string live_command(const PipelineState& s, const std::string& arg) {
    std::string why;
    if (arg.rfind("start ", 0) == 0) {
        auto* engine = instance(s.engines, arg.substr(6));
        if (!engine) return "err no engine plugin named " + arg.substr(6);
        audio::CfarConfig config = s.listen();
        if (!s.pipeline->start(engine, nullptr, config, why)) return "err " + why;
        return "ok " + s.pipeline->state();
    }
    if (arg == "heard") return "ok " + s.pipeline->take_heard();
    if (arg == "lose") return s.pipeline->lose_device_for_test(), "ok " + s.pipeline->state();  // as if unplugged
    if (arg.rfind("feed ", 0) == 0) {  // a file's speech, silently, as if the device had played it all at once
        std::vector<float> samples;
        if (!s.pipeline->running()) return "err not listening";
        if (!audio::read_file(widen(arg.substr(5)), samples, why)) return "err " + why;
        s.pipeline->hear_for_test(samples.data(), samples.size());
        return "ok " + s.pipeline->state();
    }
    if (arg == "stop")
        s.stop_listening();
    else if (arg != "state")
        return commands::USAGE;
    return "ok " + s.pipeline->state();
}

/// IPC `capture start` (default output, loopback), `capture start <Listen to label>`, `capture stop`, `capture take
/// <engine>`, `capture save <wav path>`.
/// @param s Main's.
/// @param arg What follows `capture`.
/// @return The IPC reply, or USAGE.
std::string capture_command(const PipelineState& s, const std::string& arg) {
    static audio::Capture capture;
    std::string why;
    if (arg == "start") {
        if (!capture.start_loopback(why)) return "err " + why;
        LOG_INFO(g_log, "recording %s (loopback)", capture.device_name().c_str());
        return "ok recording " + capture.device_name();
    }
    if (arg.rfind("start ", 0) == 0) {
        auto src = std::find_if(s.sources.begin(), s.sources.end(), [&](auto& o) { return o.first == arg.substr(6); });
        if (src == s.sources.end()) return "err no source " + arg.substr(6) + " (see devices)";  // not shown
        if (!capture.start(&src->second, why)) return "err " + why;
        LOG_INFO(g_log, "recording %s", src->first.c_str());
        return "ok recording " + capture.device_name();
    }
    if (arg == "stop") {
        capture.stop();
        return std::string("ok stopped");
    }
    if (arg.rfind("save ", 0) == 0) {  // `capture save <wav path>`: what was recorded so far, as a file
        std::vector<float> samples = capture.take();
        if (!audio::write_wav(widen(arg.substr(5)), samples, why)) return "err " + why;
        return "ok seconds=" + std::to_string(samples.size() / audio::SAMPLE_RATE);
    }
    if (arg.rfind("take ", 0) == 0) {
        auto* engine = instance(s.engines, arg.substr(5));
        if (!engine) return "err no engine plugin named " + arg.substr(5);
        std::vector<float> samples = capture.take();
        float peak = 0;
        for (float v : samples) peak = std::fmax(peak, std::fabs(v));
        char head[96];
        std::snprintf(head, sizeof head, "ok seconds=%.1f peak=%.3f text=", samples.size() / (double)audio::SAMPLE_RATE,
                      peak);
        std::vector<models::Result> results;
        if (!samples.empty()) engine->process(samples.data(), samples.size(), results);
        std::string out = head;
        for (auto& r : results) out += r.text + " ";
        LOG_INFO(g_log, "capture take: %.1f s, %zu results", samples.size() / (double)audio::SAMPLE_RATE,
                 results.size());
        LOG_TRACE(g_log, "%s", out.c_str());  // the text only at trace (privacy)
        return out;
    }
    return commands::USAGE;
}

/// IPC `model <engine> <model path>`, `transcribe <engine> <audio file>`.
/// @param s Main's.
/// @param name `model` or `transcribe`.
/// @param arg What follows it.
/// @return The IPC reply, or USAGE.
std::string model_command(const PipelineState& s, const std::string& name, const std::string& arg) {
    size_t sp2 = arg.find(' ');
    auto* engine = instance(s.engines, arg.substr(0, sp2));
    if (!engine || sp2 == std::string::npos) return commands::USAGE;
    std::wstring path = widen(arg.substr(sp2 + 1));
    if (name == "model") {
        if (!engine->load(path)) return std::string("err not loaded, see the log");
        s.loaded_model = s.load_key(arg.substr(0, sp2), narrow(path));
        return std::string("ok loaded");
    }
    std::vector<float> samples;
    std::string why;
    if (!audio::read_file(path, samples, why)) return "err " + why;
    std::vector<models::Result> results;
    engine->process(samples.data(), samples.size(), results);
    if (results.empty()) return std::string("err no text, see the log");
    std::string out = "ok language=" + results[0].language + " text=";
    for (auto& r : results) out += r.text + " ";
    out.pop_back();
    return out;
}

/// IPC `fetch [state]`: idle, downloading, done or `err` (fetch_reply() in main); `fetch start <model>`: a catalog
/// model, by its name; `fetch cancel`.
/// @param s Main's.
/// @param arg What follows `fetch`.
/// @return The IPC reply, or USAGE.
std::string fetch_command(const PipelineState& s, const std::string& arg) {
    if (arg.rfind("start ", 0) == 0) {
        for (auto& c : s.catalog)
            if (c.name == arg.substr(6)) {
                std::error_code ec;
                if (std::filesystem::exists(c.path, ec))
                    return "err " + c.name + " is already downloaded";                          // not shown
                if (!s.start_fetch(c)) return "err " + s.fetching + " is already downloading";  // not shown
                return "ok downloading " + c.name;
            }
        return "err no model to download named " + arg.substr(6);
    }
    if (arg == "cancel") return std::string(s.cancel_fetch() ? "ok cancelled" : "err nothing is downloading");
    if (arg.empty() || arg == "state") return s.fetch_state();
    return commands::USAGE;
}

}  // namespace

void register_pipeline_commands(commands::Dispatcher& dispatcher, PipelineState state) {
    using commands::Stage;
    using Arg = const std::string&;
    auto s = std::make_shared<const PipelineState>(std::move(state));
    dispatcher.add({"live", "live start <engine>|stop|state|heard|lose|feed <audio file>", Stage::Plugins,  // not shown
                    [s](Arg arg) { return live_command(*s, arg); }});
    dispatcher.add({"capture", "capture start [<source>]|stop|take <engine>|save <wav path>",  // not shown
                    Stage::Plugins, [s](Arg arg) { return capture_command(*s, arg); }});
    dispatcher.add({"devices", "devices", Stage::Plugins, [s](Arg) {  // the Input page's sources and models
                        std::string out = "ok";
                        for (auto& src : s->sources) out += " | " + src.first;
                        for (auto& m : s->models) out += " | model: " + m.first;
                        for (auto& c : s->catalog) out += " | download: " + c.label;
                        return out;
                    }});
    dispatcher.add({"model", "model <engine plugin> <path>", Stage::Plugins,  // not shown
                    [s](Arg arg) { return model_command(*s, "model", arg); }});
    dispatcher.add({"transcribe", "transcribe <engine plugin> <path>", Stage::Plugins,  // not shown
                    [s](Arg arg) { return model_command(*s, "transcribe", arg); }});
    dispatcher.add({"detect", "detect <engine plugin> <audio file>", Stage::Plugins,  // not shown
                    [s](Arg arg) { return detect_command(*s, arg); }});
    dispatcher.add({"result",
                    "result <partial|final|clear|paragraph|late|restart|sure=<0-1>, joined by +> [text]",  // not shown
                    Stage::Plugins, [s](Arg arg) { return result_command(*s->router, arg); }});
    dispatcher.add({"play", "play <audio file>|stop", Stage::Window, [](Arg arg) {  // not shown; on the default output
                        std::string why;
                        if (arg == "stop")
                            audio::stop_playing();
                        else if (!audio::play_file(widen(arg), why))
                            return "err " + why;
                        return std::string("ok playing=") + (audio::playing() ? "1" : "0");
                    }});
    dispatcher.add({"fetch", "fetch [state] | fetch start <model> | fetch cancel", Stage::Window,  // not shown
                    [s](Arg arg) { return fetch_command(*s, arg); }});
}

}  // namespace rty::app
