/// @file
/// The fixed-text-engine example plugin: an engine that understands nothing. Its "model" is a text file, and every clip
/// of speech gets the file's next line. It shows what an engine needs besides the recognition: a model catalog, a
/// load() that can fail, a setting on Home, and debug marks for tools/viewer.
/// To make it yours: change its name in CMakeLists.txt first. Then load your model in load(), and put what it makes of
/// the samples into the result in process().
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <vector>
#include "rty/plugins/plugin_api.h"

namespace {

using rty::plugins::Field;

constexpr size_t SAMPLES_PER_MS = 16;  ///< an engine always gets 16 kHz mono

/// How loud some samples are.
/// @param samples The samples.
/// @param count How many, at least 1.
/// @return Their root mean square, 0 to 1.
double loudness(const float* samples, size_t count) {
    double sum = 0;
    for (size_t i = 0; i < count; ++i) sum += samples[i] * samples[i];
    return std::sqrt(sum / (double)count);
}

/// The plugin's object. load() and process() can come on different threads, and on_change on the UI thread: hence the
/// mutex.
class FixedTextEngine : public rty::models::Engine {
public:
    /// Registers the settings page.
    /// @param host What the app offers the plugin.
    explicit FixedTextEngine(rty::plugins::Host& host) : host_(host), log_(host.log()) {
        rty::plugins::SettingsPage page;
        page.title = "Fixed text";
        Field language{"language", "People speak", Field::Type::Choice, "en"};
        language.description = "Which language the fixed text is in";
        language.choices = {"en", "tr"};
        language.choice_labels = {"English", "Türkçe · Turkish"};
        language.group = "Languages";  // with primary: on Home, and in the first start's language step
        language.primary = true;
        page.fields = {language};
        page.on_change = [this](const std::string& key, const std::string& value) {
            std::lock_guard<std::mutex> lock(mutex_);
            if (key == "language") language_ = value;
        };
        host.register_settings_page(page);
    }

    /// Reads the sentences. It's called again when the user picks another model.
    /// @param model_path The model file: one of the catalog's, or any other the user put in the models folder.
    /// @return False if it can't be read or holds no text; the app says so, and the log says why.
    bool load(const std::wstring& model_path) override {
        std::vector<std::string> sentences;
        std::ifstream file{std::filesystem::path(model_path)};
        for (std::string line; std::getline(file, line);)
            if (!line.empty()) sentences.push_back(line);
        if (sentences.empty()) {
            LOG_ERROR(log_, "no text in the model file \"%s\"", rty::narrow(model_path).c_str());
            return false;
        }
        LOG_INFO(log_, "loaded %zu sentences", sentences.size());
        std::lock_guard<std::mutex> lock(mutex_);
        sentences_ = std::move(sentences);
        next_ = 0;
        return true;
    }

    /// Answers a clip with the next sentence.
    /// @param samples The clip.
    /// @param count Its length in samples.
    /// @param out Gets one result, or none for a silent clip (the first call is one: it warms an engine up).
    void process(const float* samples, size_t count, std::vector<rty::models::Result>& out) override {
        if (count == 0 || loudness(samples, count) < 0.001) return;
        std::lock_guard<std::mutex> lock(mutex_);
        if (sentences_.empty()) return;  // no model yet

        rty::models::Result result;
        result.text = sentences_[next_++ % sentences_.size()];
        result.flags = rty::models::RESULT_FINAL;  // live listening takes everything an engine returns as settled
        result.language = language_;
        result.confidence = 1;  // 0 to 1, or -1 if the engine can't tell
        result.end_ms = (int64_t)(count / SAMPLES_PER_MS);
        // What was said is private: an engine logs it at trace only, which is off unless the user turns it on.
        LOG_TRACE(log_, "\"%s\"", result.text.c_str());
        if (host_.tracing()) mark(samples, count, result.text);
        out.push_back(result);
    }

private:
    /// Debug marks on the audio's timeline, for tools/viewer (r-tp0-bench --trace): how loud each 100 ms are, as a
    /// series, and the text, as a label. Times count from the clip's start; the app places them in the stream.
    /// @param samples The clip.
    /// @param count Its length in samples.
    /// @param text What the engine made of it.
    void mark(const float* samples, size_t count, const std::string& text) {
        constexpr size_t STEP = 100 * SAMPLES_PER_MS;
        for (size_t at = 0; at < count; at += STEP)
            host_.trace_value("loudness", (double)(at / SAMPLES_PER_MS),
                              loudness(samples + at, std::min(STEP, count - at)));
        host_.trace_event("text", 0, text);
    }

    rty::plugins::Host& host_;            ///< the app
    const rty::logging::Logger& log_;     ///< tagged [fixed-text-engine][Plugins][App]
    std::mutex mutex_;                    ///< guards what follows
    std::vector<std::string> sentences_;  ///< the model
    size_t next_ = 0;                     ///< how many clips got an answer
    std::string language_;                ///< setting: the text's language
};

}  // namespace

// The catalog: the models the app offers to download. This address doesn't exist, so nothing can be downloaded. To try
// the engine, put a text file named fixed-text-demo.bin in the models folder: the app takes it for this model.
const rty::models::ModelInfo rty_plugin_models[] = {
    {"fixed-text-demo",                                                   // the name in logs and settings
     "https://example.invalid/fixed-text-demo.bin",                       // HTTPS; the last part is the file's name
     "23424edf5e35017d4df653cf375c3d37ec0a96aef041c889ab3b001f99ed4977",  // SHA-256, checked after the download
     "MIT",                                                               // the model's own license
     43,                                                                  // the file's size in bytes
     1,                                                                   // graphics memory in bytes, about
     "Demo text",                                                         // its name for users...
     "The same two sentences again and again",                            // ...and what it's good for
     true},                                                               // recommended: one per catalog
};
const size_t rty_plugin_model_count = std::size(rty_plugin_models);

void* rty_plugin_create(rty::plugins::Host& host) {
    return static_cast<rty::models::Engine*>(new FixedTextEngine(host));
}
void rty_plugin_destroy(void* object) { delete static_cast<rty::models::Engine*>(object); }
