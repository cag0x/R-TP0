/// @file
/// rty-llama.dll: language models for r-tp0-bench's second step (rty/bench/text_model.h), through the runner the
/// translator plugin uses too. Not a plugin: only the bench loads it, and it isn't shipped.
/// @ingroup plugin_llama
#include "rty/bench/text_model.h"
#include "runner.h"

namespace {

/// The bench's TextModel over a Runner.
class LlamaText : public rty::bench::TextModel {
public:
    /// @param log The bench's logger.
    explicit LlamaText(const rty::logging::Logger& log) : runner_(log) {}
    bool load(const std::wstring& path) override { return runner_.load(path); }
    bool answer(const std::string& prompt, int most_tokens, rty::bench::Answer& answer, std::string& why) override {
        rty::llama::Answer a;
        if (!runner_.answer(prompt, most_tokens, a, why)) return false;
        answer = {a.text, a.ms, a.prompt_tokens, a.reused_tokens, a.new_tokens, a.cut};
        return true;
    }

private:
    rty::llama::Runner runner_;  ///< the model
};

}  // namespace

/// Makes a model object (rty::bench::TEXT_MODEL_CREATE).
/// @param log The bench's logger; must outlive the object.
/// @return It; free it with rty_text_model_destroy().
extern "C" [[gnu::dllexport]] rty::bench::TextModel* rty_text_model_create(const rty::logging::Logger& log) {
    return new LlamaText(log);
}
/// Frees a model object (rty::bench::TEXT_MODEL_DESTROY).
/// @param model The object.
extern "C" [[gnu::dllexport]] void rty_text_model_destroy(rty::bench::TextModel* model) { delete model; }
