#pragma once
/// @file
/// The clip rules: where speech was found, the clips cut for the engine; and the chain that feeds them, from the
/// audio through a denoiser and the detectors.
#include <algorithm>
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
    int post_ms = 1000;       ///< audio after the last alarm; an alarm within it continues the clip (issue #16)
    int max_ms = 25000;       ///< longest clip, backlog counted (Whisper hears 30 s); talk goes on in the next clip
    int min_speech_ms = 300;  ///< clips with less alarm time are dropped
    int overlap_ms = 500;     ///< a clip's end, kept to start the next one when the audio runs on (for gluing)
    int min_clip_ms = 0;      ///< a shorter clip gets the audio before it added to its start, up to this; 0: off
    int update_ms = 1000;     ///< while a clip grows, the engine hears it this often, for provisional text; 0: off
};

/// How often the engine can hear growing clips: a slower one less often, a really slow one not at all, as on such a PC
/// they would only delay the final text. Without them the clips are short (ClipMaker::shorten()), or text would come
/// later than before issue #16.
class Pace {
public:
    /// The engine ran. Two runs in a row over SLOW_MS end the updates: one alone happens on any PC. From an
    /// engine that was never fast one over four times that is enough: waiting for a second would make the first text
    /// very late. Three in a row within half of SLOW_MS start them again: short clips are a little faster than long
    /// ones, so it doesn't go back and forth.
    /// @param took_ms Its time.
    void ran(double took_ms) {
        took_ms_ = took_ms;
        slow_ = took_ms > 4 * SLOW_MS && !was_fast_ ? 2 : took_ms > SLOW_MS ? slow_ + 1 : 0;
        fast_ = took_ms * 2 <= SLOW_MS ? fast_ + 1 : 0;
        was_fast_ |= fast_ > 0;
        live_ = live_ ? slow_ < 2 : fast_ >= 3;
    }
    /// The time from one update to the next.
    /// @param update_ms ClipConfig::update_ms.
    /// @return It, or twice the engine's last run: updates take at most half of its time.
    double gap_ms(int update_ms) const { return std::max((double)update_ms, 2 * took_ms_); }
    /// Whether growing clips go to the engine.
    /// @param update_ms ClipConfig::update_ms.
    /// @return True if updates are on and the engine keeps up.
    bool live(int update_ms) const { return update_ms > 0 && live_; }

private:
    static constexpr double SLOW_MS = 1000;  ///< a run that takes longer is too slow for text while someone talks

    bool was_fast_ = false;  ///< some run was: a slow one is then the clip's fault, not the engine's
    double took_ms_ = 0;     ///< the engine's time for its last run
    bool live_ = true;       ///< the engine keeps up, as far as known
    int slow_ = 0;           ///< slow runs in a row
    int fast_ = 0;           ///< fast runs in a row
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
    /// The clip being made, as far as it got.
    /// @return It, until the next cell(); nullptr without one, or with less speech than a clip needs.
    const Clip* growing() const;
    /// Short clips (0.5 s after speech, 5 s at most), for when no provisional text shows: it would be a long wait for
    /// the final one. A post_ms or max_ms that isn't the default was chosen by the user and stays.
    /// @param on True for short ones, from the next cell() on; a clip already longer ends there.
    void shorten(bool on);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;  ///< the rules' state
};

/// The samples to hear, with NaN and Inf made silent. One would stay in a filter's state, and every later level would
/// be NaN: no speech found again until listening restarts (#200).
/// @param samples The samples.
/// @param count How many.
/// @param copy Where a silenced copy goes, if one is needed.
/// @return samples if they're all finite, else copy's data.
const float* finite_samples(const float* samples, size_t count, std::vector<float>& copy);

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
    /// The clip being made, as far as it got.
    /// @return ClipMaker::growing(), until the next feed().
    const Clip* growing() const;
    /// Short clips.
    /// @param on See ClipMaker::shorten().
    void shorten(bool on);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;  ///< the chain's state
};

/// @}

}  // namespace rty::audio
