/// @file
/// Implementation of detector.h.
/// @ingroup plugin_silero
#include "detector.h"
#include <algorithm>
#include <cstring>
#include "whisper.h"

/// @cond
asm(".section .rdata,\"dr\"\n.balign 16\nsilero_model:\n.incbin \"" RTY_VOICE_MODEL "\"\nsilero_model_end:\n.text\n");
extern "C" const char silero_model[], silero_model_end[];
/// @endcond

namespace rty::silero {
namespace {
constexpr size_t WINDOW = 512;  ///< Silero's window, 32 ms

/// The built-in model, read like a file.
struct Memory {
    const char* at = silero_model;  ///< how far it was read
    /// Reads on.
    /// @param self The Memory.
    /// @param out Gets the bytes.
    /// @param size How many at most.
    /// @return How many.
    static size_t read(void* self, void* out, size_t size) {
        auto& m = *static_cast<Memory*>(self);
        size = std::min(size, (size_t)(silero_model_end - m.at));
        std::memcpy(out, m.at, size);
        m.at += size;
        return size;
    }
    /// Whether all was read.
    /// @param self The Memory.
    /// @return True at the end.
    static bool eof(void* self) { return static_cast<Memory*>(self)->at == silero_model_end; }
    /// Nothing to close.
    static void close(void*) {}
};
}  // namespace

VoiceDetector::VoiceDetector(const logging::Logger& parent) : log_("Voice", parent) {
    whisper_log_set([](ggml_log_level, const char*, void*) {}, nullptr);
    whisper_vad_context_params p = whisper_vad_default_context_params();
    p.n_threads = 1;
    Memory m;
    whisper_model_loader loader{&m, Memory::read, Memory::eof, Memory::close};
    vad_ = whisper_vad_init_with_params(&loader, p);
    if (!vad_) LOG_ERROR(log_, "the voice model didn't load: every sound counts as speech");
}

VoiceDetector::~VoiceDetector() { whisper_vad_free(vad_); }

void VoiceDetector::reset(int cell_ms) {
    cell_ = (size_t)16 * (size_t)cell_ms;
    in_.clear();
    heard_ = decided_ = 0;
    if (vad_) whisper_vad_reset_state(vad_);
}

void VoiceDetector::feed(const float* samples, size_t count, std::vector<float>& speech) {
    in_.insert(in_.end(), samples, samples + count);
    size_t at = 0;
    for (; in_.size() - at >= WINDOW; at += WINDOW) {
        float p = vad_ && whisper_vad_detect_speech_no_reset(vad_, in_.data() + at, (int)WINDOW)
                      ? whisper_vad_probs(vad_)[0]
                      : 1;
        heard_ += WINDOW;
        for (; decided_ + cell_ / 2 < heard_; decided_ += cell_)  // the cells whose middle was heard
            speech.push_back(std::clamp(p - sure_ + 0.5f, 0.0f, 1.0f));
    }
    in_.erase(in_.begin(), in_.begin() + (long)at);
}

}  // namespace rty::silero
