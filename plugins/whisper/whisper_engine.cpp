// The whisper engine plugin: speech in any language -> English text, with whisper.cpp on the GPU (Vulkan).
//
// GPU safety: the card and its driver enforce their own thermal and power limits, and nothing here touches clocks,
// voltages or fans. What this plugin does control, it keeps conservative:
// - VRAM: the GPU is used only if the model fits in free VRAM with `vram_reserve_mb` to spare (for games and the
//   desktop); otherwise the load is refused with the reason, rather than starving other apps or the driver.
// - The model is loaded once; each transcription runs on a whisper_state (its own buffers) from a pool of up to
//   parallel_runs, so that many can run at once. A load waits for running transcriptions (model_mutex_).
// - Bounded jobs: at most MAX_SECONDS of audio per process() call, so each GPU job is short.
// - Release: the model and its VRAM are freed on unload, on loading another model, and when the plugin is destroyed.
#include <windows.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <condition_variable>
#include <mutex>
#include <shared_mutex>
#include "ggml-backend.h"
#include "rty/plugins/plugin_api.h"
#include "whisper.h"

namespace {

using rty::plugins::Field;

constexpr size_t SAMPLE_RATE = 16000;
constexpr size_t MAX_SECONDS = 30;  // whisper's own window; also caps each GPU job
constexpr uint64_t MiB = 1024 * 1024;

// whisper.cpp and ggml log through one global callback. They write lines in pieces, so pieces are joined first.
std::mutex g_log_mutex;
const rty::logging::Logger* g_log = nullptr;
std::string g_log_line;

void whisper_log(ggml_log_level level, const char* text, void*) {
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

std::string utf8(const std::wstring& w) {
    std::string out;
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    out.resize(n);
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), out.data(), n, nullptr, nullptr);
    return out;
}

// The model file, read through _wfopen so any Unicode path works.
size_t file_read(void* f, void* out, size_t n) { return fread(out, 1, n, (FILE*)f); }
bool file_eof(void* f) { return feof((FILE*)f) != 0; }
void file_close(void* f) { fclose((FILE*)f); }

}  // namespace

// Multilingual models only: every one is used to translate into English. large-v3-turbo is in on request (user,
// 2026-12-07) though it was tuned without the translate task: fast, but it may transcribe instead of translating.
// vram_bytes: estimates (model + compute buffers), to be replaced by measured values.
const rty::models::ModelInfo rty_plugin_models[] = {
    {"tiny-q5_1", "https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-tiny-q5_1.bin",
     "818710568da3ca15689e31a743197b520007872ff9576237bda97bd1b469c3d7", "MIT", 32152673, 250 * MiB},
    {"base-q5_1", "https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-base-q5_1.bin",
     "422f1ae452ade6f30a004d7e5c6a43195e4433bc370bf23fac9cc591f01a8898", "MIT", 59707625, 350 * MiB},
    {"small-q5_1", "https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-small-q5_1.bin",
     "ae85e4a935d7a567bd102fe55afc16bb595bdb618e11b2fc7591bc08120411bb", "MIT", 190085487, 700 * MiB},
    {"medium-q5_0", "https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-medium-q5_0.bin",
     "19fea4b380c3a618ec4723c3eef2eb785ffba0d0538cf43f8f235e7b3b34220f", "MIT", 539212467, 1400 * MiB},
    {"large-v2-q5_0", "https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-large-v2-q5_0.bin",
     "3a214837221e4530dbc1fe8d734f302af393eb30bd0ed046042ebf4baf70f6f2", "MIT", 1080732091, 2400 * MiB},
    {"large-v3-q5_0", "https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-large-v3-q5_0.bin",
     "d75795ecff3f83b5faa89d1900604ad8c780abd5739fae406de19f23ecd98ad1", "MIT", 1081140203, 2400 * MiB},
    // Turbo: large-v3 with 4 decoder layers, much faster; tuned for transcription, weak at translating to English.
    {"large-v3-turbo-q5_0", "https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-large-v3-turbo-q5_0.bin",
     "394221709cd5ad1f40c46e6031ca61bce88931e6e088c188294c6d5a55ffa7e2", "MIT", 574041195, 1600 * MiB},
};
const size_t rty_plugin_model_count = std::size(rty_plugin_models);

namespace {

class WhisperEngine : public rty::models::Engine {
public:
    explicit WhisperEngine(rty::plugins::Host& host) : host_(host), log_(host.log()) {
        {
            std::lock_guard<std::mutex> lock(g_log_mutex);
            if (!g_log) g_log = &log_;
        }
        whisper_log_set(whisper_log, nullptr);

        rty::plugins::SettingsPage page;
        page.title = "Whisper";
        Field language{"language", "Spoken language", Field::Type::Choice, "auto"};
        language.choices.push_back("auto");
        for (int i = 0; i <= whisper_lang_max_id(); ++i) language.choices.push_back(whisper_lang_str(i));
        page.fields = {
            language,
            {"translate", "Translate to English", Field::Type::Bool, "true"},
            run_on_field(),
            {"vram_reserve_mb", "VRAM kept free (MB)", Field::Type::Int, "1024", 256, 16384, {}, true},
            {"threads", "CPU threads", Field::Type::Int, "4", 1, 32, {}, true},
            {"no_speech_percent", "No-speech chance limit (%)", Field::Type::Int, "60", 1, 100, {}, true},
            {"keep_language", "Keep a confident language (auto)", Field::Type::Bool, "true", 0, 0, {}, true},
            {"language_confidence", "Language confidence (%)", Field::Type::Int, "70", 1, 100, {}, true},
            {"parallel_runs", "Transcriptions at once", Field::Type::Int, "1", 1, 8, {}, true},
        };
        page.on_change = [this](const std::string& key, const std::string& value) {
            std::lock_guard<std::mutex> lock(mutex_);
            if (key == "language") language_ = value;
            if (key == "translate") translate_ = value == "true";
            if (key == "device") device_ = value;
            if (key == "vram_reserve_mb") vram_reserve_ = std::stoull(value) * MiB;
            if (key == "threads") threads_ = std::stoi(value);
            if (key == "no_speech_percent") no_speech_ = std::stoi(value) / 100.0f;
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
        std::lock_guard<std::mutex> lock(mutex_);
        free_model();
        if (model_path.empty()) {
            LOG_ERROR(log_, "no model path");
            return false;
        }
        FILE* f = _wfopen(model_path.c_str(), L"rb");
        if (!f) {
            LOG_ERROR(log_, "can't open the model %s", utf8(model_path).c_str());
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
        params.use_gpu = device_ != "cpu";
        if (params.use_gpu && !(gpu = pick_gpu(model_path, file_bytes, params.gpu_device))) {
            fclose(f);
            return false;  // pick_gpu logged why; the user picks a smaller model or turns the GPU off
        }
        size_t free_before = 0, free_after = 0, total = 0;
        if (gpu) ggml_backend_dev_memory(gpu, &free_before, &total);
        whisper_model_loader loader{f, file_read, file_eof, file_close};  // whisper closes it
        ctx_ = whisper_init_with_params_no_state(&loader, params);
        if (!ctx_) {
            LOG_ERROR(log_, "whisper couldn't load %s", utf8(model_path).c_str());
            return false;
        }
        size_t free_model = 0;
        if (gpu) ggml_backend_dev_memory(gpu, &free_model, &total);
        whisper_state* first = whisper_init_state(ctx_);  // at load, so the first clip doesn't wait and memory is known
        if (!first) {
            LOG_ERROR(log_, "no memory to run %s", utf8(model_path).c_str());
            whisper_free(ctx_);
            ctx_ = nullptr;
            return false;
        }
        idle_.push_back(first);
        states_ = 1;
        gpu_ = gpu;
        warned_parallel_ = false;
        LOG_INFO(log_, "loaded %s on the %s", utf8(model_path).c_str(), gpu ? "GPU" : "CPU");
        if (gpu) {
            ggml_backend_dev_memory(gpu, &free_after, &total);
            state_bytes_ = free_model > free_after ? free_model - free_after : 0;
            LOG_INFO(log_, "VRAM used by the model: %lld MB, of which a transcription state %zu MB; %zu MB left free",
                     ((long long)free_before - (long long)free_after) / (long long)MiB, state_bytes_ / MiB,
                     free_after / MiB);
        }
        return true;
    }

    // With language "auto": short clips are often unsure of their language, so a clip that is at least
    // language_confidence_ sure uses its own detection, and an unsure one the language a running average of the
    // detections favours.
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
        if (count > MAX_SECONDS * SAMPLE_RATE) {
            LOG_WARN(log_, "%zu s of audio in one call: only the last %zu s are used", count / SAMPLE_RATE,
                     MAX_SECONDS);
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
        p.print_progress = p.print_realtime = p.print_timestamps = p.print_special = false;
        if (whisper_full_with_state(ctx_, state, p, samples, (int)count) != 0) {
            LOG_ERROR(log_, "whisper_full failed");
            return;
        }
        const char* lang = whisper_lang_str(whisper_full_lang_id_from_state(state));
        for (int i = 0; i < whisper_full_n_segments_from_state(state); ++i) {
            rty::models::Result r;
            r.text = whisper_full_get_segment_text_from_state(state, i);
            size_t first = r.text.find_first_not_of(' ');
            r.text.erase(0, first == std::string::npos ? r.text.size() : first);
            // Not speech: only a sound tag like [BLANK_AUDIO] or (laughing), or OpenAI whisper's own rule: a high
            // no-speech chance *and* unsure words (mean token log-probability below -1). The chance alone is high
            // for real speech in short clips.
            float no_speech = whisper_full_get_segment_no_speech_prob_from_state(state, i);
            if (log_.enabled(rty::logging::Level::Trace)) {
                std::string tokens;
                for (int t = 0; t < whisper_full_n_tokens_from_state(state, i); ++t) {
                    char tok[96];
                    std::snprintf(tok, sizeof tok, " [%s %.2f]",
                                  whisper_full_get_token_text_from_state(ctx_, state, i, t),
                                  whisper_full_get_token_p_from_state(state, i, t));
                    tokens += tok;
                }
                LOG_TRACE(log_, "segment %d %lld..%lld ms (%s): \"%s\" tokens:%s", i,
                          (long long)whisper_full_get_segment_t0_from_state(state, i) * 10,
                          (long long)whisper_full_get_segment_t1_from_state(state, i) * 10, lang, r.text.c_str(),
                          tokens.c_str());
            }
            double logprob = 0;
            int n_tokens = whisper_full_n_tokens_from_state(state, i);
            for (int t = 0; t < n_tokens; ++t)
                logprob += std::log(std::max(whisper_full_get_token_p_from_state(state, i, t), 1e-6f));
            logprob = n_tokens ? logprob / n_tokens : -10;
            // A sound tag ([BLANK_AUDIO], (laughing), *laughs*), or no word at all ("-", "..."): not speech.
            bool tag =
                r.text.size() >= 2 &&
                ((r.text.front() == '[' || r.text.front() == '(') && (r.text.back() == ']' || r.text.back() == ')') &&
                     r.text.find_first_of("])") == r.text.size() - 1 ||
                 r.text.front() == '*' && r.text.back() == '*' && r.text.find('*', 1) == r.text.size() - 1);
            tag = tag || std::none_of(r.text.begin(), r.text.end(), [](char c) {
                      return std::isalnum((unsigned char)c) || (unsigned char)c >= 0x80;  // UTF-8 letters count
                  });
            if (r.text.empty() || tag || (no_speech > no_speech_limit && logprob < -1.0)) {
                LOG_DEBUG(log_, "dropped \"%s\" (no-speech %.0f%%, mean logprob %.2f)", r.text.c_str(), no_speech * 100,
                          logprob);
                continue;
            }
            LOG_DEBUG(log_, "kept \"%s\" (no-speech %.0f%%, mean logprob %.2f)", r.text.c_str(), no_speech * 100,
                      logprob);
            if (host_.tracing()) {  // for tools/viewer: what whisper made of the clip, and how sure it was
                double t0 = whisper_full_get_segment_t0_from_state(state, i) * 10.0;
                char sure[48];
                std::snprintf(sure, sizeof sure, " (logprob %.2f, no-speech %.0f%%)", logprob, no_speech * 100);
                host_.trace_event("segments", t0, r.text + sure);
                host_.trace_value("no_speech", t0, no_speech);
                host_.trace_value("mean_logprob", t0, logprob);
            }
            r.flags = rty::models::RESULT_FINAL;
            r.language = lang ? lang : "";
            r.start_ms = whisper_full_get_segment_t0_from_state(state, i) * 10;
            r.end_ms = whisper_full_get_segment_t1_from_state(state, i) * 10;
            float sum = 0;
            int tokens = whisper_full_n_tokens_from_state(state, i);
            for (int t = 0; t < tokens; ++t) sum += whisper_full_get_token_p_from_state(state, i, t);
            r.confidence = tokens ? sum / tokens : -1;
            out.push_back(r);
        }
    }

private:
    // Another transcription state, if it fits with vram_reserve_mb left free. Called with mutex_ held.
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

    void warn_parallel(const char* why) {
        if (warned_parallel_) return;
        warned_parallel_ = true;
        LOG_WARN(log_,
                 "transcriptions at once: %d set, only %d run: %s. Clips wait for a free one, so text comes "
                 "later; lower the setting or use a smaller model.",
                 parallel_, states_, why);
    }

    void unload() {
        std::unique_lock<std::shared_mutex> model(model_mutex_);
        std::lock_guard<std::mutex> lock(mutex_);
        free_model();
    }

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

    static bool is_gpu(ggml_backend_dev_t d) {
        auto type = ggml_backend_dev_type(d);
        return type == GGML_BACKEND_DEVICE_TYPE_GPU || type == GGML_BACKEND_DEVICE_TYPE_IGPU;
    }
    static std::string label(ggml_backend_dev_t d) {
        return std::string(ggml_backend_dev_name(d)) + ": " + ggml_backend_dev_description(d);
    }

    // "Run on": the user's choice of device, listing this PC's GPUs. Used at the next model load.
    static Field run_on_field() {
        Field f{"device", "Run on (next load)", Field::Type::Choice, "auto"};
        f.choices = {"auto", "cpu"};
        for (size_t i = 0; i < ggml_backend_dev_count(); ++i)
            if (is_gpu(ggml_backend_dev_get(i))) f.choices.push_back(label(ggml_backend_dev_get(i)));
        return f;
    }

    // The GPU to use: the one the user chose, or for "auto" the first discrete one, else the first integrated one;
    // only if it has room for the model plus the reserve. Sets index to its place among GPUs, as whisper's
    // gpu_device counts. Logs every device and the decision.
    ggml_backend_dev_t pick_gpu(const std::wstring& path, uint64_t file_bytes, int& index) {
        uint64_t need = file_bytes + file_bytes / 4 + 300 * MiB;  // unknown model: file + buffers, roughly
        std::string name = utf8(path.substr(path.find_last_of(L"\\/") + 1));
        for (auto& m : rty_plugin_models)
            if (name == std::string("ggml-") + m.name + ".bin") need = m.vram_bytes;
        ggml_backend_dev_t gpu = nullptr;
        int gpus = 0;
        for (int pass = 0; pass < 2 && !gpu; ++pass) {  // pass 0: discrete GPUs, pass 1: integrated
            gpus = 0;
            for (size_t i = 0; i < ggml_backend_dev_count(); ++i) {
                ggml_backend_dev_t d = ggml_backend_dev_get(i);
                auto type = ggml_backend_dev_type(d);
                if (pass == 0) {
                    size_t free_bytes = 0, total = 0;
                    ggml_backend_dev_memory(d, &free_bytes, &total);
                    LOG_INFO(log_, "device %s: %s, %s, %zu MB free of %zu MB", ggml_backend_dev_name(d),
                             ggml_backend_dev_description(d),
                             type == GGML_BACKEND_DEVICE_TYPE_GPU    ? "discrete GPU"
                             : type == GGML_BACKEND_DEVICE_TYPE_IGPU ? "integrated GPU"
                                                                     : "other",
                             free_bytes / MiB, total / MiB);
                }
                if (!is_gpu(d)) continue;
                bool wanted = device_ == "auto"
                                  ? type == (pass == 0 ? GGML_BACKEND_DEVICE_TYPE_GPU : GGML_BACKEND_DEVICE_TYPE_IGPU)
                                  : label(d) == device_;
                if (!gpu && wanted) {
                    gpu = d;
                    index = gpus;
                }
                ++gpus;
            }
        }
        if (!gpu) {
            LOG_ERROR(log_, "no GPU %s: choose another device in \"Run on\", or the CPU",
                      device_ == "auto" ? "found" : ("named " + device_).c_str());
            return nullptr;
        }
        size_t free_bytes = 0, total = 0;
        ggml_backend_dev_memory(gpu, &free_bytes, &total);
        if (free_bytes < need + vram_reserve_) {
            LOG_ERROR(log_,
                      "not loading on %s: needs ~%llu MB + %llu MB kept free, only %zu MB free. "
                      "Pick a smaller model, close other GPU apps, or choose another device in \"Run on\"",
                      ggml_backend_dev_description(gpu), (unsigned long long)(need / MiB),
                      (unsigned long long)(vram_reserve_ / MiB), free_bytes / MiB);
            return nullptr;
        }
        LOG_INFO(log_, "using %s: needs ~%llu MB, %zu MB free", ggml_backend_dev_description(gpu),
                 (unsigned long long)(need / MiB), free_bytes / MiB);
        return gpu;
    }

    rty::logging::Logger log_;
    rty::plugins::Host& host_;
    std::shared_mutex model_mutex_;  // shared by transcriptions, exclusive for load/unload
    std::mutex mutex_;               // guards the settings, tracked_ and the state pool
    std::condition_variable free_states_;
    std::vector<whisper_state*> idle_;
    int states_ = 0, parallel_ = 1;
    int max_states_ = 1 << 30;          // lowered when VRAM runs out
    ggml_backend_dev_t gpu_ = nullptr;  // the GPU the model is on, or nullptr for the CPU
    size_t state_bytes_ = 0;            // VRAM of the last state made, to check the next one fits
    bool warned_parallel_ = false;
    whisper_context* ctx_ = nullptr;
    std::string language_ = "auto";
    bool translate_ = true;
    std::string device_ = "auto";  // "auto", "cpu", or a GPU's label
    uint64_t vram_reserve_ = 1024 * MiB;
    int threads_ = 4;
    float no_speech_ = 0.6f;
    bool keep_language_ = true;
    float language_confidence_ = 0.7f;
    std::vector<float> tracked_;  // running average of language probabilities, by whisper language id
};

}  // namespace

void* rty_plugin_create(rty::plugins::Host& host) { return static_cast<rty::models::Engine*>(new WhisperEngine(host)); }
void rty_plugin_destroy(void* object) { delete static_cast<rty::models::Engine*>(object); }
