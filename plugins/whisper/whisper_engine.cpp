/// @file
/// The whisper engine plugin: speech in any language -> English text, with whisper.cpp on the GPU (Vulkan).
///
/// GPU safety: the card and its driver enforce their own thermal and power limits, and nothing here touches clocks,
/// voltages or fans. What this plugin does control, it keeps conservative:
/// - VRAM: the GPU is used only if the model fits in free VRAM with `vram_reserve_mb` to spare (for games and the
/// desktop); otherwise the load is refused with the reason, rather than starving other apps or the driver.
/// - The model is loaded once; each transcription runs on a whisper_state (its own buffers) from a pool of up to
/// parallel_runs, so that many can run at once. A load waits for running transcriptions (model_mutex_).
/// - Bounded jobs: at most MAX_SECONDS of audio per process() call, so each GPU job is short.
/// - Release: the model and its VRAM are freed on unload, on loading another model, and when the plugin is destroyed.
/// @ingroup plugin_whisper
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <iterator>
#include <map>
#include <condition_variable>
#include <mutex>
#include <shared_mutex>
#include "ggml-backend.h"
#include "rty/plugins/plugin_api.h"
#include "speech_filter.h"
#include "whisper.h"

namespace {

using rty::plugins::Field;

/// Languages' own names, for the "People speak" list ("日本語 · Japanese"); a language not here shows its English
/// name only.
static const std::map<std::string, const char*> NATIVE_NAMES = {
    {"ar", "العربية"},    {"bg", "Български"},  {"ca", "Català"},     {"cs", "Čeština"},
    {"da", "Dansk"},      {"de", "Deutsch"},    {"el", "Ελληνικά"},   {"es", "Español"},
    {"fa", "فارسی"},      {"fi", "Suomi"},      {"fr", "Français"},   {"he", "עברית"},
    {"hi", "हिन्दी"},      {"hr", "Hrvatski"},   {"hu", "Magyar"},     {"id", "Bahasa Indonesia"},
    {"it", "Italiano"},   {"ja", "日本語"},     {"ko", "한국어"},     {"ms", "Bahasa Melayu"},
    {"nl", "Nederlands"}, {"no", "Norsk"},      {"pl", "Polski"},     {"pt", "Português"},
    {"ro", "Română"},     {"ru", "Русский"},    {"sk", "Slovenčina"}, {"sr", "Српски"},
    {"sv", "Svenska"},    {"th", "ไทย"},        {"tl", "Tagalog"},    {"tr", "Türkçe"},
    {"uk", "Українська"}, {"vi", "Tiếng Việt"}, {"zh", "中文"},
};

/// "People speak": "Find out by itself" first, then every language by its English name, as "<native> · <English>".
/// @return The field.
static Field language_field() {
    Field f{"language",
            "People speak",
            Field::Type::Choice,
            "auto",
            0,
            0,
            {"auto"},
            false,
            "Pick the language if you know it: subtitles come faster and with fewer mistakes",
            "Languages"};
    f.choice_labels = {"Find out by itself"};
    f.primary = true;
    std::vector<std::pair<std::string, std::string>> named;  // English name, code
    for (int i = 0; i <= whisper_lang_max_id(); ++i) {
        std::string english = whisper_lang_str_full(i);
        if (!english.empty()) english[0] = (char)toupper((unsigned char)english[0]);
        named.push_back({english, whisper_lang_str(i)});
    }
    std::sort(named.begin(), named.end());
    for (auto& [english, code] : named) {
        auto native = NATIVE_NAMES.find(code);
        f.choices.push_back(code);
        f.choice_labels.push_back(native == NATIVE_NAMES.end() ? english
                                                               : std::string(native->second) + " · " + english);
    }
    return f;
}

constexpr size_t SAMPLE_RATE = 16000;  ///< whisper's input, and the app's audio
constexpr size_t MAX_SECONDS = 30;     ///< whisper's own window; also caps each GPU job
constexpr uint64_t MiB = 1024 * 1024;  ///< bytes in a mebibyte

/// whisper.cpp and ggml log through one global callback. They write lines in pieces, so pieces are joined first.
std::mutex g_log_mutex;                       ///< guards g_log and g_log_line
const rty::logging::Logger* g_log = nullptr;  ///< the first engine's logger, or nullptr
std::string g_log_line;                       ///< the line being joined

/// whisper.cpp's and ggml's log callback: joins the pieces, then logs whole lines (whisper's chatter at debug).
/// @param level The piece's level.
/// @param text The piece.
/// @param user Unused.
void whisper_log(ggml_log_level level, const char* text, void* user) {
    std::lock_guard<std::mutex> lock(g_log_mutex);
    if (!g_log) return;
    g_log_line += text;
    if (g_log_line.empty() || g_log_line.back() != '\n') return;
    g_log_line.pop_back();
    if (level == GGML_LOG_LEVEL_ERROR)
        LOG_ERROR(*g_log, "%s", g_log_line.c_str());
    else if (level == GGML_LOG_LEVEL_WARN)
        LOG_WARN(*g_log, "%s", g_log_line.c_str());
    else
        LOG_DEBUG(*g_log, "%s", g_log_line.c_str());  // whisper is chatty: debug level only
    g_log_line.clear();
}

// The model file, read through _wfopen so any Unicode path works: whisper_model_loader's callbacks.
/// Reads from the model file.
/// @param f The FILE*.
/// @param out Where to.
/// @param n How many bytes.
/// @return The bytes read.
size_t file_read(void* f, void* out, size_t n) { return fread(out, 1, n, (FILE*)f); }
/// Whether the model file is at its end.
/// @param f The FILE*.
/// @return True at the end.
bool file_eof(void* f) { return feof((FILE*)f) != 0; }
/// Closes the model file.
/// @param f The FILE*.
void file_close(void* f) { fclose((FILE*)f); }

}  // namespace

/// Multilingual models only: every one is used to translate into English. large-v3-turbo is in on request (user,
/// 2026-12-07) though it was tuned without the translate task: fast, but it may transcribe instead of translating.
/// vram_bytes: measured (issue #21): the most graphics memory the process used while transcribing, minus what was in
/// use before (nvidia-smi every 100 ms, r-tp0-bench on jfk.wav x4, the median of 3 runs, rounded up to 10 MiB), on an
/// RTX 5070 through Vulkan, with one transcription state (parallel_runs 1); each further parallel run adds a state.
const rty::models::ModelInfo rty_plugin_models[] = {
    {"tiny-q5_1", "https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-tiny-q5_1.bin",
     "818710568da3ca15689e31a743197b520007872ff9576237bda97bd1b469c3d7", "MIT", 32152673, 220 * MiB},
    {"base-q5_1", "https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-base-q5_1.bin",
     "422f1ae452ade6f30a004d7e5c6a43195e4433bc370bf23fac9cc591f01a8898", "MIT", 59707625, 260 * MiB, "Fast",
     "For older PCs"},
    {"small-q5_1", "https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-small-q5_1.bin",
     "ae85e4a935d7a567bd102fe55afc16bb595bdb618e11b2fc7591bc08120411bb", "MIT", 190085487, 460 * MiB, "Balanced",
     "Good for most games and videos", true},
    {"medium-q5_0", "https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-medium-q5_0.bin",
     "19fea4b380c3a618ec4723c3eef2eb785ffba0d0538cf43f8f235e7b3b34220f", "MIT", 539212467, 940 * MiB, "Accurate",
     "Fewer mistakes, needs a good graphics card"},
    {"large-v2-q5_0", "https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-large-v2-q5_0.bin",
     "3a214837221e4530dbc1fe8d734f302af393eb30bd0ed046042ebf4baf70f6f2", "MIT", 1080732091, 1620 * MiB},
    {"large-v3-q5_0", "https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-large-v3-q5_0.bin",
     "d75795ecff3f83b5faa89d1900604ad8c780abd5739fae406de19f23ecd98ad1", "MIT", 1081140203, 1620 * MiB, "Most accurate",
     "Needs a strong graphics card"},
    // Turbo: large-v3 with 4 decoder layers, much faster; tuned for transcription, weak at translating to English.
    {"large-v3-turbo-q5_0", "https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-large-v3-turbo-q5_0.bin",
     "394221709cd5ad1f40c46e6031ca61bce88931e6e088c188294c6d5a55ffa7e2", "MIT", 574041195, 980 * MiB},
};
const size_t rty_plugin_model_count = std::size(rty_plugin_models);

namespace {

/// The engine: whisper.cpp behind the Engine interface, with its settings page and a pool of transcription states.
class WhisperEngine : public rty::models::Engine {
public:
    /// Registers the settings page; the first engine also becomes whisper.cpp's log target.
    /// @param host The app's side.
    explicit WhisperEngine(rty::plugins::Host& host) : host_(host), log_(host.log()) {
        {
            std::lock_guard<std::mutex> lock(g_log_mutex);
            if (!g_log) g_log = &log_;
        }
        whisper_log_set(whisper_log, nullptr);

        rty::plugins::SettingsPage page;
        page.title = "Whisper";
        // key, label, type, default, min, max, choices, advanced, description, group
        // "true"/"false" stay the values, so a saved Bool from before reads the same.
        Field translate{"translate",
                        "Show subtitles in",
                        Field::Type::Choice,
                        "true",
                        0,
                        0,
                        {"true", "false"},
                        false,
                        "English translates everything to English. \"The spoken language\" writes down what's said, "
                        "without translating",
                        "Languages"};
        translate.choice_labels = {"English", "The spoken language"};
        translate.primary = true;
        page.fields = {
            language_field(),
            translate,
            run_on_field(),
            {"vram_reserve_mb",
             "Graphics memory left for games",
             Field::Type::Int,
             "1024",
             256,
             16384,
             {},
             true,
             "The model won't load if less than this would be left",
             "Model details"},
            {"threads",
             "Processor threads",
             Field::Type::Int,
             "4",
             1,
             32,
             {},
             true,
             "How many processor cores the model uses when it runs on the processor",
             "Model details"},
            {"no_speech_percent",
             "Skip unsure silence",
             Field::Type::Int,
             "60",
             1,
             100,
             {},
             true,
             "Drops a clip when the model thinks there's no speech with at least this chance",
             "Model details"},
            {"keep_language",
             "Keep a language once sure",
             Field::Type::Bool,
             "true",
             0,
             0,
             {},
             true,
             "With \"Find out by itself\": stick to a language found with this confidence",
             "Model details"},
            {"language_confidence",
             "Confidence",
             Field::Type::Int,
             "70",
             1,
             100,
             {},
             true,
             "How sure the model must be before it sticks to a language",
             "Model details"},
            {"parallel_runs",
             "Clips at once",
             Field::Type::Int,
             "1",
             1,
             8,
             {},
             true,
             "More keeps up with fast talk but needs more graphics memory",
             "Model details"},
            {"vad_model",
             "Speech detector model",
             Field::Type::File,
             "",
             0,
             0,
             {},
             true,
             "Lets Whisper skip silence itself with a Silero VAD model file (.bin). Leave empty to keep it off",
             "Model details"},
        };
        for (auto& f : page.fields) {
            if (f.key == "vram_reserve_mb") f.unit = "MB";
            if (f.key == "no_speech_percent" || f.key == "language_confidence") f.unit = "%";
            if (f.key == "language_confidence") f.depends_on = "keep_language";
            if (f.key == "vad_model") f.filter = "Speech detector model|*.bin";
        }
        page.on_change = [this](const std::string& key, const std::string& value) {
            std::lock_guard<std::mutex> lock(mutex_);
            if (key == "language") language_ = value;
            if (key == "translate") translate_ = value == "true";
            if (key == "device") device_ = value;
            if (key == "vram_reserve_mb") vram_reserve_ = std::stoull(value) * MiB;
            if (key == "threads") threads_ = std::stoi(value);
            if (key == "no_speech_percent") no_speech_ = std::stoi(value) / 100.0f;
            if (key == "vad_model") vad_model_ = value;
            if (key == "keep_language") keep_language_ = value == "true";
            if (key == "language_confidence") language_confidence_ = std::stoi(value) / 100.0f;
            if (key == "parallel_runs") {
                parallel_ = std::stoi(value);
                max_states_ = 1 << 30;  // try again: VRAM may be free now
                warned_parallel_ = false;
                free_states_.notify_all();
            }
            if (key == "language" || key == "keep_language") tracked_.clear();
        };
        host.register_settings_page(page);
    }

    ~WhisperEngine() override {
        unload();
        std::lock_guard<std::mutex> lock(g_log_mutex);
        if (g_log == &log_) {
            g_log = nullptr;
            whisper_log_set(nullptr, nullptr);  // whisper's default: stderr, which a GUI app doesn't have
        }
    }

    bool load(const std::wstring& model_path) override {
        std::unique_lock<std::shared_mutex> model(model_mutex_);
        std::string device;
        uint64_t reserve;
        {
            // Only this long: on_change needs mutex_ on the UI thread, and reading a big model takes seconds. The rest
            // is safe with model_mutex_ alone: no transcription runs.
            std::lock_guard<std::mutex> lock(mutex_);
            free_model();
            device = device_;
            reserve = vram_reserve_;
        }
        if (model_path.empty()) {
            LOG_ERROR(log_, "no model path");
            return false;
        }
        FILE* f = _wfopen(model_path.c_str(), L"rb");
        if (!f) {
            LOG_ERROR(log_, "can't open the model %s", rty::narrow(model_path).c_str());
            return false;
        }
        _fseeki64(f, 0, SEEK_END);
        uint64_t file_bytes = _ftelli64(f);
        _fseeki64(f, 0, SEEK_SET);

        if (!IsProcessorFeaturePresent(PF_AVX2_INSTRUCTIONS_AVAILABLE)) {
            fclose(f);
            LOG_ERROR(log_, "this CPU lacks AVX2, which this build of whisper needs");
            return false;
        }
        whisper_context_params params = whisper_context_default_params();
        ggml_backend_dev_t gpu = nullptr;
        params.use_gpu = device != "cpu";
        if (params.use_gpu && !(gpu = pick_gpu(model_path, file_bytes, device, reserve, params.gpu_device))) {
            fclose(f);
            return false;  // pick_gpu logged why; the user picks a smaller model or turns the GPU off
        }
        size_t free_before = 0, free_after = 0, total = 0;
        if (gpu) ggml_backend_dev_memory(gpu, &free_before, &total);
        whisper_model_loader loader{f, file_read, file_eof, file_close};  // whisper closes it
        ctx_ = whisper_init_with_params_no_state(&loader, params);
        if (!ctx_) {
            LOG_ERROR(log_, "whisper couldn't load %s", rty::narrow(model_path).c_str());
            return false;
        }
        size_t free_model = 0;
        if (gpu) ggml_backend_dev_memory(gpu, &free_model, &total);
        whisper_state* first = whisper_init_state(ctx_);  // at load, so the first clip doesn't wait and memory is known
        if (!first) {
            LOG_ERROR(log_, "no memory to run %s", rty::narrow(model_path).c_str());
            whisper_free(ctx_);
            ctx_ = nullptr;
            return false;
        }
        {
            std::lock_guard<std::mutex> lock(mutex_);
            idle_.push_back(first);
            states_ = 1;
            gpu_ = gpu;
            warned_parallel_ = false;
        }
        LOG_INFO(log_, "loaded %s on the %s", rty::narrow(model_path).c_str(), gpu ? "GPU" : "CPU");
        if (gpu) {
            ggml_backend_dev_memory(gpu, &free_after, &total);
            state_bytes_ = free_model > free_after ? free_model - free_after : 0;
            LOG_INFO(log_, "VRAM used by the model: %lld MB, of which a transcription state %zu MB; %zu MB left free",
                     ((long long)free_before - (long long)free_after) / (long long)MiB, state_bytes_ / MiB,
                     free_after / MiB);
        }
        return true;
    }

    /// With language "auto": short clips are often unsure of their language, so a clip that is at least
    /// language_confidence_ sure uses its own detection, and an unsure one the language a running average of the
    /// detections favours.
    /// @param state A state to detect with.
    /// @param samples The clip, 16 kHz mono.
    /// @param count Its sample count.
    /// @param threads CPU threads for the mel spectrogram.
    /// @return The language's code, e.g. "en"; "auto" if detection failed.
    std::string pick_language(whisper_state* state, const float* samples, size_t count, int threads) {
        std::vector<float> probs(whisper_lang_max_id() + 1);
        if (whisper_pcm_to_mel_with_state(ctx_, state, samples, (int)count, threads) != 0 ||
            whisper_lang_auto_detect_with_state(ctx_, state, 0, threads, probs.data()) < 0) {
            LOG_WARN(log_, "language detection failed: whisper detects it itself");
            return "auto";
        }
        std::lock_guard<std::mutex> lock(mutex_);
        if (tracked_.size() != probs.size()) tracked_.assign(probs.size(), 0.0f);
        // shortcut: equal weight for the newest clip and all before it; make it a setting if switches feel slow.
        for (size_t i = 0; i < probs.size(); ++i) tracked_[i] = 0.5f * tracked_[i] + 0.5f * probs[i];
        int top = (int)(std::max_element(probs.begin(), probs.end()) - probs.begin());
        int kept = (int)(std::max_element(tracked_.begin(), tracked_.end()) - tracked_.begin());
        int use = probs[top] >= language_confidence_ ? top : kept;
        LOG_DEBUG(log_, "language: clip says %s %.0f%%, tracked %s %.0f%% -> %s", whisper_lang_str(top),
                  probs[top] * 100, whisper_lang_str(kept), tracked_[kept] * 100, whisper_lang_str(use));
        return whisper_lang_str(use);
    }

    void process(const float* samples, size_t count, std::vector<rty::models::Result>& out) override {
        std::shared_lock<std::shared_mutex> model(model_mutex_);
        std::unique_lock<std::mutex> lock(mutex_);
        if (!ctx_) {
            LOG_ERROR(log_, "process() without a loaded model");
            return;
        }
        int64_t cut_ms = 0;  // the start left out: results still count from the clip's start (issue #247)
        if (count > MAX_SECONDS * SAMPLE_RATE && vad_model_.empty()) {  // with the VAD, whisper windows it itself
            LOG_WARN(log_, "%zu s of audio in one call: only the last %zu s are used", count / SAMPLE_RATE,
                     MAX_SECONDS);
            cut_ms = (int64_t)((count - MAX_SECONDS * SAMPLE_RATE) * 1000 / SAMPLE_RATE);
            samples += count - MAX_SECONDS * SAMPLE_RATE;
            count = MAX_SECONDS * SAMPLE_RATE;
        }
        // A free state, or a new one while under parallel_runs and VRAM allows; else wait for one. A clip is never
        // dropped for lack of a state: it waits, and the pool stops growing.
        whisper_state* state = nullptr;
        for (;;) {
            free_states_.wait(lock, [&] { return !idle_.empty() || states_ < std::min(parallel_, max_states_); });
            if (!idle_.empty()) {
                state = idle_.back();
                idle_.pop_back();
                break;
            }
            if (state = new_state(); state) break;
            max_states_ = states_;  // full: later clips wait for a running one
        }
        std::string language_setting = language_;
        bool translate = translate_, keep_language = keep_language_;
        int threads = threads_;
        float no_speech_limit = no_speech_;
        std::string vad_model = vad_model_;
        lock.unlock();
        struct Release {  // the state goes back to the pool however process() ends
            WhisperEngine* e;
            whisper_state* s;
            ~Release() {
                {
                    std::lock_guard<std::mutex> l(e->mutex_);
                    e->idle_.push_back(s);
                }
                e->free_states_.notify_one();
            }
        } release{this, state};
        whisper_full_params p = whisper_full_default_params(WHISPER_SAMPLING_GREEDY);
        std::string language = language_setting == "auto" && keep_language
                                   ? pick_language(state, samples, count, threads)
                                   : language_setting;
        p.language = language.c_str();
        p.translate = translate;
        p.n_threads = threads;
        p.no_context = true;
        p.vad = !vad_model.empty();  // whisper.cpp's Silero VAD keeps only the speech (issue #51)
        p.vad_model_path = vad_model.c_str();
        p.print_progress = p.print_realtime = p.print_timestamps = p.print_special = false;
        if (whisper_full_with_state(ctx_, state, p, samples, (int)count) != 0) {
            LOG_ERROR(log_, "whisper_full failed");
            return;
        }
        const char* lang = whisper_lang_str(whisper_full_lang_id_from_state(state));
        bool trace = log_.enabled(rty::logging::Level::Trace);
        for (int i = 0; i < whisper_full_n_segments_from_state(state); ++i) {
            rty::models::Result r;
            r.text = whisper_full_get_segment_text_from_state(state, i);
            size_t first = r.text.find_first_not_of(' ');
            r.text.erase(0, first == std::string::npos ? r.text.size() : first);
            int64_t t0 = cut_ms + whisper_full_get_segment_t0_from_state(state, i) * 10;  // in 10 ms steps
            int64_t t1 = cut_ms + whisper_full_get_segment_t1_from_state(state, i) * 10;
            float no_speech = whisper_full_get_segment_no_speech_prob_from_state(state, i);
            // One pass over the tokens: mean probability (the confidence), mean log-probability, the trace text.
            int n_tokens = whisper_full_n_tokens_from_state(state, i);
            double logprob = 0;
            float p_sum = 0;
            std::string tokens;
            for (int t = 0; t < n_tokens; ++t) {
                float p_t = whisper_full_get_token_p_from_state(state, i, t);
                p_sum += p_t;
                logprob += std::log(std::max(p_t, 1e-6f));
                if (trace) {
                    char tok[96];
                    std::snprintf(tok, sizeof tok, " [%s %.2f]",
                                  whisper_full_get_token_text_from_state(ctx_, state, i, t), p_t);
                    tokens += tok;
                }
            }
            logprob = n_tokens ? logprob / n_tokens : -10;
            LOG_TRACE(log_, "segment %d %lld..%lld ms (%s): \"%s\" tokens:%s", i, (long long)t0, (long long)t1, lang,
                      r.text.c_str(), tokens.c_str());
            bool drop = rty::whisper::not_speech(r.text, no_speech, no_speech_limit, logprob);
            LOG_TRACE(log_, "%s \"%s\" (no-speech %.0f%%, mean logprob %.2f)", drop ? "dropped" : "kept",
                      r.text.c_str(), no_speech * 100, logprob);
            if (drop) continue;
            if (host_.tracing()) {  // for tools/viewer: what whisper made of the clip, and how sure it was
                char sure[48];
                std::snprintf(sure, sizeof sure, " (logprob %.2f, no-speech %.0f%%)", logprob, no_speech * 100);
                host_.trace_event("segments", (double)t0, r.text + sure);
                host_.trace_value("no_speech", (double)t0, no_speech);
                host_.trace_value("mean_logprob", (double)t0, logprob);
            }
            r.flags = rty::models::RESULT_FINAL;
            r.language = lang ? lang : "";
            r.start_ms = t0;
            r.end_ms = t1;
            r.confidence = n_tokens ? p_sum / n_tokens : -1;
            out.push_back(r);
        }
    }

private:
    /// Another transcription state, if it fits with vram_reserve_mb left free. Called with mutex_ held.
    /// @return The state, or nullptr if it doesn't fit (warned once).
    whisper_state* new_state() {
        size_t free_before = 0, free_after = 0, total = 0;
        if (gpu_) {
            ggml_backend_dev_memory(gpu_, &free_before, &total);
            if (free_before < state_bytes_ + vram_reserve_) {
                warn_parallel("it would leave less than the VRAM reserve free");
                return nullptr;
            }
        }
        whisper_state* state = whisper_init_state(ctx_);
        if (!state) {
            warn_parallel("whisper couldn't make another state");
            return nullptr;
        }
        ++states_;
        if (gpu_) {
            ggml_backend_dev_memory(gpu_, &free_after, &total);
            state_bytes_ = free_before > free_after ? free_before - free_after : state_bytes_;
            LOG_INFO(log_, "transcription state %d ready: %zu MB of VRAM, %zu MB left free", states_,
                     state_bytes_ / MiB, free_after / MiB);
            if (free_after < vram_reserve_)
                LOG_WARN(log_, "less than the VRAM reserve (%llu MB) is free now: games may stutter",
                         (unsigned long long)(vram_reserve_ / MiB));
        } else {
            LOG_INFO(log_, "transcription state %d ready", states_);
        }
        return state;
    }

    /// Warns, once per load or parallel_runs change, that fewer transcriptions run at once than parallel_runs asks for.
    /// @param why Why no more fit.
    void warn_parallel(const char* why) {
        if (warned_parallel_) return;
        warned_parallel_ = true;
        LOG_WARN(log_,
                 "transcriptions at once: %d set, only %d run: %s. Clips wait for a free one, so text comes "
                 "later; lower the setting or use a smaller model.",
                 parallel_, states_, why);
    }

    /// Frees the model, after running transcriptions finish.
    void unload() {
        std::unique_lock<std::shared_mutex> model(model_mutex_);
        std::lock_guard<std::mutex> lock(mutex_);
        free_model();
    }

    /// Frees the model and its states; nothing if none is loaded. Called with both locks held.
    void free_model() {
        if (!ctx_) return;
        for (auto* state : idle_) whisper_free_state(state);  // all idle: model_mutex_ is held exclusively
        idle_.clear();
        states_ = 0;
        whisper_free(ctx_);
        ctx_ = nullptr;
        gpu_ = nullptr;
        max_states_ = 1 << 30;
        tracked_.clear();  // another model detects differently
        LOG_INFO(log_, "model unloaded, its memory freed");
    }

    /// Whether a ggml device is a GPU, discrete or integrated.
    /// @param d The device.
    /// @return True for a GPU.
    static bool is_gpu(ggml_backend_dev_t d) {
        auto type = ggml_backend_dev_type(d);
        return type == GGML_BACKEND_DEVICE_TYPE_GPU || type == GGML_BACKEND_DEVICE_TYPE_IGPU;
    }
    /// A device's label in "Run on".
    /// @param d The device.
    /// @return "<name>: <description>".
    static std::string label(ggml_backend_dev_t d) {
        return std::string(ggml_backend_dev_name(d)) + ": " + ggml_backend_dev_description(d);
    }

    /// "Run on": the user's choice of device, listing this PC's GPUs. Used at the next model load.
    /// @return The field.
    static Field run_on_field() {
        Field f{"device",
                "Use the graphics card",
                Field::Type::Choice,
                "auto",
                0,
                0,
                {"auto", "cpu"},
                false,
                "Much faster. Turn off only if games stutter while subtitles run",
                "Speed and graphics card"};
        f.choice_labels = {"Automatic", "Processor only"};
        std::vector<ggml_backend_dev_t> gpus;
        for (size_t i = 0; i < ggml_backend_dev_count(); ++i)
            if (is_gpu(ggml_backend_dev_get(i))) gpus.push_back(ggml_backend_dev_get(i));
        for (auto d : gpus) {  // one graphics card: just "Graphics card"; more: each by its name
            f.choices.push_back(label(d));
            f.choice_labels.push_back(gpus.size() == 1
                                          ? std::string("Graphics card")
                                          : std::string("Graphics card: ") + ggml_backend_dev_description(d));
        }
        return f;
    }

    /// The GPU to use: the one the user chose, or for "auto" the first discrete one, else the first integrated one;
    /// only if it has room for the model plus the reserve. Sets index to its place among GPUs, as whisper's
    /// gpu_device counts. Logs every device and the decision.
    /// @param path The model file.
    /// @param file_bytes Its size, for a model not in the catalog.
    /// @param device The "device" setting.
    /// @param reserve How much VRAM to leave free, bytes.
    /// @param index Gets the GPU's place among GPUs.
    /// @return The GPU, or nullptr for the CPU.
    ggml_backend_dev_t pick_gpu(const std::wstring& path, uint64_t file_bytes, const std::string& device,
                                uint64_t reserve, int& index) {
        uint64_t need = file_bytes + file_bytes / 4 + 300 * MiB;  // unknown model: file + buffers, roughly
        std::string name = rty::narrow(std::filesystem::path(path).filename());
        for (auto& m : rty_plugin_models)
            if (name == std::string("ggml-") + m.name + ".bin") need = m.vram_bytes;
        std::vector<ggml_backend_dev_t> gpus;  // in whisper's gpu_device order
        for (size_t i = 0; i < ggml_backend_dev_count(); ++i) {
            ggml_backend_dev_t d = ggml_backend_dev_get(i);
            auto type = ggml_backend_dev_type(d);
            size_t free_bytes = 0, total = 0;
            ggml_backend_dev_memory(d, &free_bytes, &total);
            LOG_INFO(log_, "device %s: %s, %s, %zu MB free of %zu MB", ggml_backend_dev_name(d),
                     ggml_backend_dev_description(d),
                     type == GGML_BACKEND_DEVICE_TYPE_GPU    ? "discrete GPU"
                     : type == GGML_BACKEND_DEVICE_TYPE_IGPU ? "integrated GPU"
                                                             : "other",
                     free_bytes / MiB, total / MiB);
            if (is_gpu(d)) gpus.push_back(d);
        }
        auto first = [&](auto match) { return std::find_if(gpus.begin(), gpus.end(), match); };
        auto chosen =
            device != "auto"
                ? first([&](ggml_backend_dev_t d) { return label(d) == device; })
                : first([](ggml_backend_dev_t d) { return ggml_backend_dev_type(d) == GGML_BACKEND_DEVICE_TYPE_GPU; });
        if (chosen == gpus.end() && device == "auto") chosen = gpus.begin();  // no discrete GPU: an integrated one
        if (chosen == gpus.end()) {
            LOG_ERROR(log_, "no GPU %s: choose another device in \"Run on\", or the CPU",
                      device == "auto" ? "found" : ("named " + device).c_str());
            return nullptr;
        }
        ggml_backend_dev_t gpu = *chosen;
        index = (int)(chosen - gpus.begin());
        size_t free_bytes = 0, total = 0;
        ggml_backend_dev_memory(gpu, &free_bytes, &total);
        if (free_bytes < need + reserve) {
            LOG_ERROR(log_,
                      "not loading on %s: needs ~%llu MB + %llu MB kept free, only %zu MB free. "
                      "Pick a smaller model, close other GPU apps, or choose another device in \"Run on\"",
                      ggml_backend_dev_description(gpu), (unsigned long long)(need / MiB),
                      (unsigned long long)(reserve / MiB), free_bytes / MiB);
            return nullptr;
        }
        LOG_INFO(log_, "using %s: needs ~%llu MB, %zu MB free", ggml_backend_dev_description(gpu),
                 (unsigned long long)(need / MiB), free_bytes / MiB);
        return gpu;
    }

    rty::logging::Logger log_;             ///< the plugin's logger
    rty::plugins::Host& host_;             ///< the app's side
    std::shared_mutex model_mutex_;        ///< shared by transcriptions, exclusive for load/unload
    std::mutex mutex_;                     ///< guards the settings, tracked_ and the state pool
    std::condition_variable free_states_;  ///< signalled when a state goes back to idle_
    std::vector<whisper_state*> idle_;     ///< states not in use
    int states_ = 0;                       ///< states made, idle or in use
    int parallel_ = 1;                     ///< parallel_runs: transcriptions at once, wanted
    int max_states_ = 1 << 30;             ///< lowered when VRAM runs out
    ggml_backend_dev_t gpu_ = nullptr;     ///< the GPU the model is on, or nullptr for the CPU
    size_t state_bytes_ = 0;               ///< VRAM of the last state made, to check the next one fits
    bool warned_parallel_ = false;         ///< warned since the last load or parallel_runs change
    whisper_context* ctx_ = nullptr;       ///< the loaded model, or nullptr
    std::string language_ = "auto";        ///< the spoken language's code, or "auto"
    bool translate_ = true;                ///< translate into English, or transcribe
    std::string device_ = "auto";          ///< "auto", "cpu", or a GPU's label
    uint64_t vram_reserve_ = 1024 * MiB;   ///< VRAM left free for games and the desktop
    int threads_ = 4;                      ///< CPU threads
    std::string vad_model_;                ///< whisper.cpp's VAD model file (Silero); empty: off
    float no_speech_ = 0.6f;            ///< no-speech chance above which a segment may be dropped (whisper::not_speech)
    bool keep_language_ = true;         ///< "auto": an unsure clip uses the tracked language
    float language_confidence_ = 0.7f;  ///< "auto": how sure a clip must be to use its own language
    std::vector<float> tracked_;        ///< running average of language probabilities, by whisper language id
};

}  // namespace

void* rty_plugin_create(rty::plugins::Host& host) { return static_cast<rty::models::Engine*>(new WhisperEngine(host)); }
void rty_plugin_destroy(void* object) { delete static_cast<rty::models::Engine*>(object); }
