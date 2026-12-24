/// @file
/// The voice detector: Silero VAD decides what is speech, 32 ms at a time (#65, #173).
#pragma once
#include <atomic>
#include <vector>
#include "rty/core/logging.h"
#include "rty/core/speech.h"

struct whisper_vad_context;

namespace rty::silero {

/// @addtogroup plugin_silero
/// @{

/// Silero VAD v6.2.0, built into the plugin, behind the Detector interface. One answer per cell: the probability of a
/// voice in the 32 ms window that holds the cell's middle, moved so that `sure` lands on 0.5, the chain's limit.
class VoiceDetector : public audio::Detector {
public:
    /// Loads the built-in model.
    /// @param parent The logger the detector's own derives from.
    explicit VoiceDetector(const logging::Logger& parent);
    ~VoiceDetector() override;
    VoiceDetector(const VoiceDetector&) = delete;
    VoiceDetector& operator=(const VoiceDetector&) = delete;
    /// Whether the model loaded. Without it every cell counts as speech: nothing said gets lost, the clip rules still
    /// end clips at max_ms.
    /// @return True if it did.
    bool loaded() const { return vad_ != nullptr; }
    /// How sure of a voice it must be.
    /// @param percent 1 to 99; 50 is Silero's own limit.
    void set_sure(int percent) { sure_ = (float)percent / 100; }
    void reset(int cell_ms) override;
    void feed(const float* samples, size_t count, std::vector<float>& speech) override;

private:
    logging::Logger log_;                 ///< the detector's log
    whisper_vad_context* vad_ = nullptr;  ///< Silero, or nullptr if it didn't load
    std::atomic<float> sure_{0.5f};       ///< setting: how sure of a voice it must be
    std::vector<float> in_;               ///< audio waiting for a whole window
    size_t cell_ = 320;                   ///< samples per cell
    size_t heard_ = 0;                    ///< samples heard since reset()
    size_t decided_ = 0;                  ///< samples whose cells were answered
};

/// @}

}  // namespace rty::silero
