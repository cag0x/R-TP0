#pragma once
/// @file
/// What detector and denoiser plugins implement: finding speech, and cleaning the audio before it's looked at.
#include <cstddef>
#include <vector>

namespace rty::audio {

/// @addtogroup core_audio
/// @{

/// A speech detector: audio in, one speech probability per cell out. It only says where the speech is: the core cuts
/// the clips from its decisions with the Listening page's clip rules (see Chain).
class Detector {
public:
    virtual ~Detector() = default;
    /// Starts a new stream and forgets the audio heard so far. Called before the first feed(), and again when the
    /// audio has a gap (a device came back) or the settings changed.
    /// @param cell_ms The cell width: feed() reports one value per cell_ms of audio.
    virtual void reset(int cell_ms) = 0;
    /// Hears the next audio. Decisions may come late (a look-ahead), but always in order: the k-th value appended
    /// since reset() is for cell k, [k, k+1) x cell_ms of the stream.
    /// @param samples 16 kHz mono samples.
    /// @param count How many.
    /// @param speech One probability (0 to 1) per cell this audio lets it decide is appended here; 0.5 or more is
    ///        speech.
    virtual void feed(const float* samples, size_t count, std::vector<float>& speech) = 0;
};

/// A denoiser: audio in, the same audio with less noise out, a fixed delay behind.
class Denoiser {
public:
    virtual ~Denoiser() = default;
    /// Starts a new stream (see Detector::reset()).
    virtual void reset() = 0;
    /// How far its output lags its input; the core takes it out, so the cleaned audio lines up with the original.
    /// @return The delay in samples (16 kHz).
    virtual size_t delay_samples() const = 0;
    /// Cleans the next audio.
    /// @param samples 16 kHz mono samples.
    /// @param count How many.
    /// @param out Exactly count samples are appended: the cleaned stream, delay_samples() behind the input.
    virtual void process(const float* samples, size_t count, std::vector<float>& out) = 0;
};

/// @}

}  // namespace rty::audio
