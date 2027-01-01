/// @file
/// r-tp0-bench: the app's pipeline without the GUI, for benchmarks and scoring. Loads the engine plugins, runs audio
/// files through detector -> engine -> glue on a simulated real-time clock, and prints one JSON line per file.
///
/// ```
/// r-tp0-bench [--plugin-dir <dir>] [--engine <name>] --model <file> [--set <page>.<key>=<value>]...
///             [--log <file>] [--log-level <level>] [--settings-dir <dir>] [--parallel <n>] [--trace <dir>]
///             [--detector cfar|none|<names>] [--denoiser <name>] [--denoise detector|all] [--list <file>]
///             [--text-model <file> (--text-prompt <file> | --translator <plugin> --target <language>)
///              [--text-context <n>] [--text-tokens <n>]]
///             [<audio file>...]
/// r-tp0-bench --text-model <file> (--text-prompt <file> | --translator <plugin> --target <language>)
///             [--text-context <n>] [--text-tokens <n>] --text-list <file>
/// ```
///
/// Each line has the clips and the timeline: [ms, the whole subtitle text] each time it changed, for the jank
/// metrics (tools/baseline/jank.py); and the updates: [ms, the clip's start_ms, its text so far, models::unsure()].
///
/// `--trace` writes `<dir>\<id>.trace.json` per file: the detector's every cell ([power dB, threshold dB, alarm]), the
/// clips, and the debug marks of the detector and the engine ([track, ms, value or null, text]), for tools/viewer.
///
/// --parallel runs n files at once (for whisper, also set whisper-engine.parallel_runs); each file's timings then
/// include the contention (so fewer updates of growing clips; the final texts stay), and the wall time goes to stderr.
/// `<page>` is a plugin's name or "listening". `--list` reads one file per line, or `<id>\t<file>`, or
/// `<id>\t<file>\t<engine file>`: the detector hears the first file and the engine the second, cut at the same times
/// (the same length; e.g. denoised audio for the detector only, issue #51). `--detector none` skips the detector: the
/// whole file goes to the engine as one clip.
/// `--detector` also takes detector plugins and `cfar`, comma-separated (`cfar,level-detector`): a cell is speech
/// when any says so. `--denoiser` puts a denoiser plugin in front of the detectors; with `--denoise all` the engine
/// hears its cleaned audio too. Detector and denoiser plugins need `--parallel 1`; `--set <plugin>.<key>=<value>`
/// sets their settings as for the engine.
///
/// `--text-model` is a second step: a language model (.gguf, run by rty-llama.dll) gets every clip's text in a prompt
/// (`--text-prompt`, see rty/bench/prompt.h), e.g. to translate it. `--text-context` (0 unless given) is how many clips
/// before it go in too, with their answers; `--text-tokens` (300) where an answer is cut. Each clip then has an
/// `answer`: its text, its time (`ms`), when it would show (`emit_ms`, after the answer before it), and its tokens
/// (`prompt_tokens`, of which `reused_tokens` were known from the last prompt, and `new_tokens`; `cut` if it was cut).
/// Each line has the graphics memory the process uses with both models (`gpu_bytes`). Needs `--parallel 1`.
/// `--translator` runs that step through a translator plugin instead (#87), as the app would: the plugin loads
/// `--text-model` and translates each clip into `--target`, with `--text-context` sentences before it; no prompt file
/// (the plugin has its own), `--text-tokens` doesn't apply, and the answer's token counts are 0.
/// `--text-list` runs that step alone, without sound or a speech model: one `<id>\t<text>` a line, and a line of JSON
/// for each. Lines with the same id in a row are one talk: only they are each other's context. They all come at 0 ms,
/// so their `emit_ms` is the time the talk's answers took so far.
/// Exit code: 0 when every file ran, 1 if any failed, 2 for a usage error.
/// @ingroup bench
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include "rty/bench/prompt.h"
#include "rty/bench/text_model.h"
#include "rty/core/audio_file.h"
#include "rty/core/gpu.h"
#include "rty/core/logging.h"
#include "rty/core/utf8.h"
#include "rty/pipeline/listening.h"
#include "rty/pipeline/offline.h"
#include "rty/plugins/fields.h"
#include "rty/plugins/loader.h"

using rty::narrow;
using rty::widen;

static const rty::logging::Logger g_log("Bench");  ///< the bench's logger

/// A JSON string.
/// @param s The text, UTF-8.
/// @return It quoted and escaped.
static std::string json(const std::string& s) {
    std::string out = "\"";
    for (unsigned char c : s) {
        if (c == '"' || c == '\\')
            out += '\\', out += (char)c;
        else if (c == '\n')
            out += "\\n";
        else if (c < 0x20) {
            char u[8];
            std::snprintf(u, sizeof u, "\\u%04x", c);
            out += u;
        } else
            out += (char)c;  // UTF-8 passes through
    }
    return out + "\"";
}

/// Every field once, as the app does when a page appears: its override or its default. Overrides used are erased.
/// @param page The page.
/// @param overrides `<page>.<key>` -> value, from `--set`.
/// @param prefix The page's name in overrides.
/// @param why What's wrong, on failure.
/// @return False if a value isn't valid.
static bool apply_page(const rty::plugins::SettingsPage& page, std::map<std::string, std::string>& overrides,
                       const std::string& prefix, std::string& why) {
    for (auto& f : page.fields) {
        auto it = overrides.find(prefix + "." + f.key);
        std::string value = it == overrides.end() ? f.default_value : it->second, normal;
        if (!rty::plugins::check_value(f, value, normal, why)) return why = prefix + "." + f.key + " " + why, false;
        if (it != overrides.end()) overrides.erase(it);
        page.on_change(f.key, normal);
    }
    return true;
}

/// Prints what's wrong and the usage to stderr.
/// @param why What's wrong.
/// @return 2, the usage error's exit code.
static int usage(const char* why) {
    std::fprintf(
        stderr,
        "r-tp0-bench: %s\nusage: r-tp0-bench [--plugin-dir <dir>] [--engine <name>] --model <file> "
        "[--set <page>.<key>=<value>]... [--log <file>] [--log-level <level>] [--settings-dir <dir>] "
        "[--parallel <n>] [--trace <dir>] [--detector cfar|none|<names>] [--denoiser <name>] "
        "[--denoise detector|all] [--list <file>] [--text-model <file> --text-prompt <file> [--text-context <n>] "
        "[--text-tokens <n>] [--text-list <file>]] [<audio file>...]\n",
        why);
    return 2;
}

/// The graphics memory this process uses.
/// @return It in bytes, 0 if unknown.
static unsigned long long gpu_bytes() {
    auto gpu = rty::gpu_info();
    return gpu ? gpu->used_bytes : 0;
}

/// The second step: a language model with its prompt and the sentences before.
class TextStep {
public:
    std::wstring model;     ///< the model file
    std::wstring prompt;    ///< the prompt file
    int context = 0;        ///< how many sentences before go in too
    int most_tokens = 300;  ///< where an answer is cut

    std::string translator;  ///< a translator plugin's name, instead of the prompt and rty-llama.dll
    std::string target;      ///< the language it translates into

    /// Makes the translator plugin's instance and has it load the model.
    /// @param plugins The loaded plugins.
    /// @param why Gets what's wrong, on failure.
    /// @return False if there is no such translator or the model didn't load.
    bool load(const rty::plugins::Loader& plugins, std::string& why) {
        const rty::plugins::Plugin* p = plugins.find(translator);
        if (!p) return why = "no translator plugin named " + translator, false;
        translator_ = plugins.create<rty::models::Translator>(*p);
        if (!translator_.object) return why = translator + " isn't a translator plugin", false;
        if (!translator_.object->load(model)) return why = "the translator didn't load the model (see the log)", false;
        return true;
    }
    /// Loads rty-llama.dll, the prompt and the model.
    /// @param exe_dir Where the DLL is.
    /// @param why Gets what's wrong, on failure.
    /// @return False if one of them can't be loaded.
    bool load(const std::wstring& exe_dir, std::string& why) {
        std::ifstream file(std::filesystem::path(prompt), std::ios::binary);
        if (!file) return why = "can't read the prompt " + narrow(prompt), false;
        if (!prompt_.parse({std::istreambuf_iterator<char>(file), {}}, why)) return false;
        HMODULE dll = LoadLibraryW((exe_dir + L"\\rty-llama.dll").c_str());
        if (!dll) return why = "can't load rty-llama.dll (built with RTY_LLAMA)", false;
        auto create = (rty::bench::TextModelCreate)(void*)GetProcAddress(dll, rty::bench::TEXT_MODEL_CREATE);
        auto destroy = (rty::bench::TextModelDestroy)(void*)GetProcAddress(dll, rty::bench::TEXT_MODEL_DESTROY);
        if (!create || !destroy) return why = "rty-llama.dll is from another build", false;
        model_ = {create(g_log), destroy};
        if (!model_->load(model)) return why = "the text model didn't load (see the log)", false;
        return true;
    }
    /// Frees the translator plugin's instance: before the Loader unloads its DLL.
    void unload() { translator_ = {}; }
    /// Forgets the sentences before: another talk begins.
    void restart() { before_.clear(), free_ms_ = 0; }
    /// Answers a sentence.
    /// @param text The sentence.
    /// @param now_ms When it was there, on the talk's clock.
    /// @return Its `answer` as JSON; `{"error":..}` if it failed.
    std::string answer(const std::string& text, double now_ms) {
        rty::bench::Answer a;
        std::string why;
        if (translator_.object) {
            rty::models::TranslationRequest request{text, "", target, {}};
            for (auto& b : before_) request.before.push_back({b.text, b.answer});
            auto start = std::chrono::steady_clock::now();
            rty::models::Translation t = translator_.object->translate(request);
            a.ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
            a.text = t.text;
            if (t.status != rty::models::TranslationStatus::Ok) why = t.why.empty() ? "no translation" : t.why;
        }
        if (translator_.object ? !why.empty() : !model_->answer(prompt_.fill(before_, text), most_tokens, a, why)) {
            ++failed;
            before_.clear();  // they may be what was too long: the next sentence starts without them
            return "{\"error\":" + json(why) + "}";
        }
        before_.push_back({text, a.text});
        while ((int)before_.size() > context) before_.pop_front();
        free_ms_ = std::max(free_ms_, now_ms) + a.ms;  // it waits for the answer before it
        char nums[256];
        std::snprintf(nums, sizeof nums,
                      ",\"ms\":%.1f,\"emit_ms\":%.1f,\"prompt_tokens\":%d,\"reused_tokens\":%d,\"new_tokens\":%d,"
                      "\"cut\":%s}",
                      a.ms, free_ms_, a.prompt_tokens, a.reused_tokens, a.new_tokens, a.cut ? "true" : "false");
        return "{\"text\":" + json(a.text) + nums;
    }
    int failed = 0;  ///< how many answers failed

private:
    rty::bench::Prompt prompt_;            ///< the prompt with its gaps
    std::deque<rty::bench::Turn> before_;  ///< the sentences before, at most `context`
    double free_ms_ = 0;                   ///< when the last answer was there
    /// The model, freed by the DLL that made it.
    std::unique_ptr<rty::bench::TextModel, rty::bench::TextModelDestroy> model_{nullptr, nullptr};
    rty::plugins::Instance<rty::models::Translator> translator_;  ///< with --translator
};

/// `--text-list`: the second step alone.
/// @param step The step, loaded.
/// @param path The list.
/// @return The exit code.
static int run_texts(TextStep& step, const std::wstring& path) {
    std::ifstream list{std::filesystem::path(path)};
    if (!list) return usage(("can't read " + narrow(path)).c_str());
    std::string last;
    bool first = true;
    for (std::string line; std::getline(list, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        size_t tab = line.find('\t');
        if (tab == std::string::npos) continue;
        std::string id = line.substr(0, tab), text = line.substr(tab + 1);
        if (first || id != last) step.restart();
        first = false, last = id;
        std::string answer = step.answer(text, 0);
        std::printf("{\"id\":%s,\"text\":%s,\"answer\":%s,\"gpu_bytes\":%llu}\n", json(id).c_str(), json(text).c_str(),
                    answer.c_str(), gpu_bytes());
        std::fflush(stdout);
    }
    return step.failed ? 1 : 0;
}

/// The entry point; see the file comment for the arguments.
/// @param argc The argument count.
/// @param argv The arguments.
/// @return 0 when every file ran, 1 if any failed, 2 for a usage error.
int wmain(int argc, wchar_t** argv) {
    _setmode(_fileno(stdout), _O_BINARY);  // "\n" line ends, UTF-8 bytes as they are
    wchar_t exe[MAX_PATH];
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring exe_dir = std::filesystem::path(exe).parent_path();

    std::wstring plugin_dir = exe_dir + L"\\plugins", settings_dir = exe_dir + L"\\bench-settings", log_path, model;
    std::string engine_name, level = "info";
    int parallel = 1;
    std::wstring trace_dir;
    std::map<std::string, std::string> overrides;
    bool detector = true, denoise_clips = false;
    std::vector<std::string> detector_names;  // "cfar" or plugins; empty: the CFAR
    std::string denoiser_name;
    TextStep text_step;
    std::wstring text_list;
    struct File {
        std::string id;
        std::wstring path, engine_path;  ///< engine_path: what the engine hears instead, if not empty
    };
    std::vector<File> files;
    for (int i = 1; i < argc; ++i) {
        std::wstring a = argv[i];
        if (a == L"--version") {
            std::printf("r-tp0-bench %s\n", RTY_VERSION);
            return 0;
        }
        bool has_value = i + 1 < argc;
        if (a.rfind(L"--", 0) == 0 && !has_value) return usage(("missing a value after " + narrow(a)).c_str());
        if (a == L"--plugin-dir")
            plugin_dir = argv[++i];
        else if (a == L"--engine")
            engine_name = narrow(argv[++i]);
        else if (a == L"--model")
            model = argv[++i];
        else if (a == L"--settings-dir")
            settings_dir = argv[++i];
        else if (a == L"--log")
            log_path = argv[++i];
        else if (a == L"--trace")
            trace_dir = argv[++i];
        else if (a == L"--parallel")
            parallel = std::max(1, _wtoi(argv[++i]));
        else if (a == L"--detector") {
            std::string d = narrow(argv[++i]);
            detector = d != "none";
            for (size_t at = 0; detector && at <= d.size();) {
                size_t comma = std::min(d.find(',', at), d.size());
                detector_names.push_back(d.substr(at, comma - at));
                at = comma + 1;
            }
        } else if (a == L"--denoiser")
            denoiser_name = narrow(argv[++i]);
        else if (a == L"--denoise") {
            std::wstring d = argv[++i];
            if (d != L"detector" && d != L"all") return usage("--denoise is detector or all");
            denoise_clips = d == L"all";
        } else if (a == L"--log-level")
            level = narrow(argv[++i]);
        else if (a == L"--set") {
            std::string kv = narrow(argv[++i]);
            size_t eq = kv.find('='), dot = kv.find('.');
            if (eq == std::string::npos || dot == std::string::npos || dot > eq)
                return usage(("--set wants <page>.<key>=<value>, not " + kv).c_str());
            overrides[kv.substr(0, eq)] = kv.substr(eq + 1);
        } else if (a == L"--list") {
            std::ifstream list(argv[++i]);
            if (!list) return usage(("can't read " + narrow(argv[i])).c_str());
            for (std::string line; std::getline(list, line);) {
                if (!line.empty() && line.back() == '\r') line.pop_back();
                if (line.empty()) continue;
                size_t tab = line.find('\t'), tab2 = tab == std::string::npos ? tab : line.find('\t', tab + 1);
                if (tab == std::string::npos)
                    files.push_back({line, widen(line), {}});
                else if (tab2 == std::string::npos)
                    files.push_back({line.substr(0, tab), widen(line.substr(tab + 1)), {}});
                else
                    files.push_back({line.substr(0, tab), widen(line.substr(tab + 1, tab2 - tab - 1)),
                                     widen(line.substr(tab2 + 1))});
            }
        } else if (a == L"--text-model") {
            text_step.model = argv[++i];
        } else if (a == L"--text-prompt") {
            text_step.prompt = argv[++i];
        } else if (a == L"--translator") {
            text_step.translator = narrow(argv[++i]);
        } else if (a == L"--target") {
            text_step.target = narrow(argv[++i]);
        } else if (a == L"--text-list") {
            text_list = argv[++i];
        } else if (a == L"--text-context" || a == L"--text-tokens") {
            int n = _wtoi(argv[++i]), least = a == L"--text-tokens" ? 1 : 0;
            if (n < least || (n == 0 && std::wstring(argv[i]) != L"0"))
                return usage((narrow(a) + " is a number from " + std::to_string(least)).c_str());
            (least ? text_step.most_tokens : text_step.context) = n;
        } else if (a.rfind(L"--", 0) == 0) {
            return usage(("unknown option " + narrow(a)).c_str());
        } else {
            files.push_back({narrow(a), a, {}});
        }
    }
    bool translating = !text_step.translator.empty();
    if (translating && (text_step.target.empty() || text_step.model.empty() || !text_step.prompt.empty()))
        return usage("--translator needs --target and --text-model, and no --text-prompt");
    if (!translating &&
        (text_step.model.empty() != text_step.prompt.empty() || (!text_list.empty() && text_step.model.empty())))
        return usage("--text-model and --text-prompt belong together, and --text-list needs both");
    if (!text_list.empty() && (!model.empty() || !files.empty()))
        return usage("--text-list takes no --model and no audio files");
    if (!text_step.model.empty() && parallel > 1) return usage("--text-model needs --parallel 1");
    if (model.empty() && text_list.empty()) return usage("--model is needed");
    rty::logging::Level lvl;
    if (!rty::logging::level_from_name(level, lvl)) return usage(("unknown log level " + level).c_str());
    rty::logging::set_level(lvl);
    if (!log_path.empty() && !rty::logging::open_file(log_path)) return usage("can't write the log file");

    std::string text_why;
    rty::plugins::Loader plugins(g_log, settings_dir + L"\\plugins");
    plugins.load_dir(plugin_dir);
    // text_step was made before the loader, so it would outlive the plugin DLL its translator comes from
    struct Unload {
        TextStep& step;
        ~Unload() { step.unload(); }
    } unload_translator{text_step};
    if (!text_list.empty()) {
        if (translating ? text_step.load(plugins, text_why) : text_step.load(exe_dir, text_why))
            return run_texts(text_step, text_list);
        std::fprintf(stderr, "r-tp0-bench: %s\n", text_why.c_str());
        return 1;
    }
    rty::plugins::Instance<rty::models::Engine> engine;
    for (auto& p : plugins.plugins()) {
        if (!p.info || p.info->kind != rty::plugins::Kind::Engine) continue;
        if (!engine_name.empty() && p.name != engine_name) continue;
        engine = plugins.create<rty::models::Engine>(p);
        break;
    }
    if (!engine.object) {
        std::fprintf(stderr, "r-tp0-bench: no engine plugin%s in %s\n",
                     engine_name.empty() ? "" : (" named " + engine_name).c_str(), narrow(plugin_dir).c_str());
        return 2;
    }
    std::string why;
    if (engine.host->page() && !apply_page(*engine.host->page(), overrides, engine.host->name(), why))
        return usage(why.c_str());
    // The detector and denoiser plugins, with their settings.
    std::vector<rty::plugins::Instance<rty::audio::Detector>> detector_plugins;
    std::vector<rty::audio::Detector*> detectors;  // nullptr: the built-in CFAR
    for (auto& name : detector_names) {
        if (name == "cfar") {
            detectors.push_back(nullptr);
            continue;
        }
        const rty::plugins::Plugin* p = plugins.find(name);
        if (p) detector_plugins.push_back(plugins.create<rty::audio::Detector>(*p));
        if (!p || !detector_plugins.back().object) return usage(("no detector plugin named " + name).c_str());
        auto& d = detector_plugins.back();
        if (d.host->page() && !apply_page(*d.host->page(), overrides, name, why)) return usage(why.c_str());
        detectors.push_back(d.object.get());
    }
    rty::plugins::Instance<rty::audio::Denoiser> denoiser;
    if (!denoiser_name.empty()) {
        const rty::plugins::Plugin* p = plugins.find(denoiser_name);
        if (p) denoiser = plugins.create<rty::audio::Denoiser>(*p);
        if (!denoiser.object) return usage(("no denoiser plugin named " + denoiser_name).c_str());
        if (denoiser.host->page() && !apply_page(*denoiser.host->page(), overrides, denoiser_name, why))
            return usage(why.c_str());
    }
    // shortcut: one instance of each, so one file at a time; make one per worker if a plugin bench needs --parallel.
    if (parallel > 1 && (!detector_plugins.empty() || denoiser.object))
        return usage("detector and denoiser plugins need --parallel 1");
    rty::audio::CfarConfig config;
    auto listening = rty::pipeline::listening_page([&config](const rty::audio::CfarConfig& c) { config = c; });
    if (!apply_page(listening, overrides, "listening", why)) return usage(why.c_str());
    if (!overrides.empty()) return usage(("no setting " + overrides.begin()->first).c_str());

    if (!engine.object->load(model)) {
        std::fprintf(stderr, "r-tp0-bench: the model didn't load (see the log)\n");
        return 1;
    }
    {  // The first call on each transcription state sets it up (seconds): not part of any file's timing.
        std::vector<std::thread> warm;
        for (int t = 0; t < parallel; ++t)
            warm.emplace_back([&] {
                std::vector<float> silence(rty::audio::SAMPLE_RATE);
                std::vector<rty::models::Result> ignored;
                engine.object->process(silence.data(), silence.size(), ignored);
            });
        for (auto& t : warm) t.join();
    }
    if (!text_step.model.empty() &&
        !(translating ? text_step.load(plugins, text_why) : text_step.load(exe_dir, text_why))) {
        std::fprintf(stderr, "r-tp0-bench: %s\n", text_why.c_str());
        return 1;
    }
    std::atomic<int> failed{0};
    std::atomic<size_t> next{0};
    std::mutex print;
    auto worker = [&] {
        for (size_t f; (f = next++) < files.size();) {
            auto& [id, path, engine_path] = files[f];
            std::vector<float> samples, engine_samples;
            std::string why;
            bool read = rty::audio::read_file(path, samples, why) &&
                        (engine_path.empty() || rty::audio::read_file(engine_path, engine_samples, why));
            if (read && !engine_path.empty() && engine_samples.size() != samples.size())
                read = false, why = "the engine file's length differs from the file's";
            if (!read) {
                std::lock_guard<std::mutex> lock(print);
                std::printf("{\"id\":%s,\"error\":%s}\n", json(id).c_str(), json(why).c_str());
                ++failed;
                continue;
            }
            auto run = !detector
                           ? rty::pipeline::run_whole(engine_path.empty() ? samples : engine_samples, *engine.object)
                           : rty::pipeline::run_offline(samples, config, *engine.object,
                                                        engine_path.empty() ? nullptr : &engine_samples, detectors,
                                                        denoiser.object.get(), denoise_clips);
            std::string clips;
            if (!text_step.model.empty()) text_step.restart();  // one thread then; without it, several come here
            for (auto& c : run.clips) {
                char nums[256];
                std::snprintf(
                    nums, sizeof nums,
                    "{\"start_ms\":%lld,\"end_ms\":%lld,\"speech_end_ms\":%lld,\"speech_ms\":%d,\"overlapped\":%s,"
                    "\"continues\":%s,\"compute_ms\":%.1f,\"emit_ms\":%.1f,",
                    c.start_ms, c.end_ms, c.speech_end_ms, c.speech_ms, c.overlapped ? "true" : "false",
                    c.continues ? "true" : "false", c.compute_ms, c.emit_ms);
                clips += (clips.empty() ? "" : ",") + std::string(nums) + "\"text\":" + json(c.text) +
                         ",\"partial\":" + json(c.partial) + ",\"glued\":" + json(c.glued);
                if (!text_step.model.empty() && !c.glued.empty())
                    clips += ",\"answer\":" + text_step.answer(c.glued, c.emit_ms);
                clips += "}";
            }
            std::string timeline;
            for (auto& s : run.timeline) {
                char ms[32];
                std::snprintf(ms, sizeof ms, "[%.1f,", s.ms);
                timeline += (timeline.empty() ? "" : ",") + std::string(ms) + json(s.text) + "]";
            }
            std::string updates;
            for (auto& u : run.updates) {
                char nums[64];
                std::snprintf(nums, sizeof nums, "[%.1f,%lld,", u.ms, u.start_ms);
                updates += (updates.empty() ? "" : ",") + std::string(nums) + json(u.text) + "," +
                           std::to_string(u.unsure) + "]";
            }
            if (!trace_dir.empty()) {
                std::string name;  // the id as a file name
                for (char ch : id) name += std::isalnum((unsigned char)ch) || ch == '-' || ch == '.' ? ch : '_';
                if (name.size() > 80) name = name.substr(name.size() - 80);
                std::string cells;
                char cell[64];
                for (auto& t : run.cells) {
                    std::snprintf(cell, sizeof cell, "%s[%.1f,%.1f,%d]", cells.empty() ? "" : ",", t.power_db,
                                  t.threshold_db, t.alarm ? 1 : 0);
                    cells += cell;
                }
                std::string marks;
                for (auto& m : run.marks) {
                    char num[64];
                    std::snprintf(num, sizeof num, ",%.1f,", m.ms);
                    std::string v = std::isnan(m.value) ? "null" : std::to_string(m.value);
                    marks += (marks.empty() ? "[" : ",[") + json(m.track) + num + v + "," + json(m.text) + "]";
                }
                std::ofstream f(std::filesystem::path(trace_dir) / (widen(name) + L".trace.json"), std::ios::binary);
                f << "{\"id\":" << json(id) << ",\"file\":" << json(narrow(path)) << ",\"cell_ms\":" << config.cell_ms
                  << ",\"cells\":[" << cells << "],\"clips\":[" << clips << "],\"marks\":[" << marks << "]}\n";
                if (!f) {
                    std::lock_guard<std::mutex> lock(print);
                    std::fprintf(stderr, "r-tp0-bench: can't write the trace for %s\n", id.c_str());
                }
            }
            std::lock_guard<std::mutex> lock(print);
            std::printf(
                "{\"id\":%s,\"audio_ms\":%.0f,\"compute_ms\":%.1f,\"text\":%s,\"clips\":[%s],\"timeline\":[%s],"
                "\"updates\":[%s]%s}\n",
                json(id).c_str(), run.audio_ms, run.compute_ms, json(run.text()).c_str(), clips.c_str(),
                timeline.c_str(), updates.c_str(),
                text_step.model.empty() ? "" : (",\"gpu_bytes\":" + std::to_string(gpu_bytes())).c_str());
            std::fflush(stdout);
        }
    };
    if (parallel > 1)
        std::fprintf(
            stderr,
            "r-tp0-bench: warning: %d files at once share the GPU, so each file's compute_ms, emit_ms and delays "
            "include their contention and are not one live stream's. The engine must allow %d at once "
            "(whisper: --set whisper-engine.parallel_runs=%d) or the files wait for each other.\n",
            parallel, parallel, parallel);
    auto start = std::chrono::steady_clock::now();
    std::vector<std::thread> threads;
    for (int t = 0; t < parallel; ++t) threads.emplace_back(worker);
    for (auto& t : threads) t.join();
    if (parallel > 1)
        std::fprintf(stderr, "r-tp0-bench: %zu files in %.1f s with %d at once\n", files.size(),
                     std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count(), parallel);
    return failed || text_step.failed ? 1 : 0;
}
