#pragma once
/// @file
/// The clip rules: where speech was found, the clips cut for the engine; and the chain that feeds them, from the
/// audio through a denoiser and the detectors.
#include <memory>
#include <vector>
#include "rty/core/speech.h"

namespace rty::audio {

/// @addtogroup core_audio
/// @{

/// How clips are cut from the decided cells, whichever detector decided them.
struct ClipConfig {
    int cell_ms = 20;         ///< cell width
    int backlog_ms = 1000;    ///< audio before the first alarm, put at the start of a clip
    int post_ms = 500;        ///< audio after the last alarm; an alarm within it continues the clip (user: 500)
    int max_ms = 5000;        ///< longest clip, backlog counted (Whisper hears 30 s); talk goes on in the next clip
    int min_speech_ms = 300;  ///< clips with less alarm time are dropped
    int overlap_ms = 500;     ///< a clip's end, kept to start the next one when the audio runs on (for gluing)
    int min_clip_ms = 0;      ///< a shorter clip gets the audio before it added to its start, up to this; 0: off
};

/// A stretch of speech, cut out for the engine.
struct Clip {
    std::vector<float> samples;   ///< 16 kHz mono
    int speech_ms = 0;            ///< time in alarm
    long long start_ms = 0;       ///< where it starts in the audio fed so far
    long long speech_end_ms = 0;  ///< where its last alarm cell ends: the talk's end, for latency
    bool talk_continues = false;  ///< cut at max_ms: the next clip carries on the same talk
    bool overlapped = false;      ///< starts with the end of the previous clip: its text may repeat words
};

/// The clip rules: decided cells in, clips out (backlog, post, max, min speech, overlap, min clip).
class ClipMaker {
public:
    /// A clip maker that has had no cells yet.
    /// @param config The rules.
    explicit ClipMaker(const ClipConfig& config);
    ~ClipMaker();
    ClipMaker(const ClipMaker&) = delete;             ///< clip makers don't copy
    ClipMaker& operator=(const ClipMaker&) = delete;  ///< clip makers don't copy

    /// The next cell, decided.
    /// @param audio Its audio: cell_ms of 16 kHz mono samples.
    /// @param speech Whether it's speech.
    /// @param out Clips that end with it are appended here.
    void cell(std::vector<float> audio, bool speech, std::vector<Clip>& out);
    /// Whether a clip is being made.
    /// @return True from a clip's first alarm until it's sent.
    bool in_clip() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;  ///< the rules' state
};

/// The chain: the audio, a denoiser if any, the detectors, then the clip rules. A cell is speech when any detector
/// says so. The denoiser's delay is taken out, so every detector and the clips see the same times.
class Chain {
public:
    /// A chain that has heard nothing yet; it resets the detectors and the denoiser.
    /// @param config The clip rules; config.cell_ms is the detectors' cell too.
    /// @param detectors At least one; not owned, they must outlive the chain.
    /// @param denoiser Cleans the audio the detectors hear, or nullptr; not owned.
    /// @param denoise_clips The clips get the cleaned audio too, not just the detectors (denoiser only).
    Chain(const ClipConfig& config, std::vector<Detector*> detectors, Denoiser* denoiser = nullptr,
          bool denoise_clips = false);
    ~Chain();
    Chain(const Chain&) = delete;             ///< chains don't copy
    Chain& operator=(const Chain&) = delete;  ///< chains don't copy

    /// Feeds the next audio.
    /// @param samples 16 kHz mono samples.
    /// @param count How many.
    /// @param out Clips finished by this audio are appended here.
    void feed(const float* samples, size_t count, std::vector<Clip>& out);
    /// Whether a clip is being made.
    /// @return ClipMaker::in_clip().
    bool in_clip() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;  ///< the chain's state
};

/// @}

}  // namespace rty::audio
