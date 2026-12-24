#pragma once
/// @file
/// The offline runner: the live pipeline over recorded audio, for r-tp0-bench and tests.
#include <string>
#include <vector>
#include "rty/core/cfar.h"
#include "rty/core/trace.h"
#include "rty/models/engine.h"

namespace rty::pipeline {

/// @addtogroup host
/// @{

/// One clip of an offline run. Times are ms on the simulated clock, which starts with the audio.
struct ClipRun {
    long long start_ms = 0;       ///< the clip's audio, start
    long long end_ms = 0;         ///< the clip's audio, end
    long long speech_end_ms = 0;  ///< its last alarm cell's end
    int speech_ms = 0;            ///< its time in alarm
    bool overlapped = false;      ///< starts with the end of the previous clip: its text may repeat words
    bool continues = false;       ///< cut at the maximum length: the next clip carries on the same talk
    double compute_ms = 0;        ///< the engine's time for it
    double emit_ms = 0;           ///< when its text would show: latency after the talk = emit_ms - speech_end_ms
    std::string text;             ///< the engine's final results
    std::string partial;          ///< its provisional words (RESULT_PARTIAL): shown after the text until replaced
    std::string glued;            ///< without the words repeated from the previous clip: what is shown
};

/// The subtitle at one moment of an offline run.
struct Shown {
    double ms = 0;     ///< since when, on the simulated clock
    std::string text;  ///< everything shown: the committed text and the provisional words after it
};

/// Provisional text of a growing clip.
struct Update {
    double ms = 0;           ///< when it would show, on the simulated clock
    long long start_ms = 0;  ///< the clip's audio, start: its ClipRun has the same
    std::string text;        ///< the provisional words
    int unsure = 0;          ///< models::unsure()
};

/// What an offline run found.
struct OfflineRun {
    std::vector<ClipRun> clips;           ///< in time order
    audio::CfarStats stats;               ///< the detector's stats at the end
    std::vector<audio::CellTrace> cells;  ///< every decided cell, for plotting
    std::vector<trace::Mark> marks;       ///< debug marks from the detector and the engine (Host::trace_*)
    std::vector<Shown> timeline;          ///< the subtitle each time it changed, for the jank metrics
    std::vector<Update> updates;          ///< every update of a growing clip
    double audio_ms = 0;                  ///< the audio's length
    double compute_ms = 0;                ///< the engine's time, all clips
    /// The whole transcript.
    /// @return Every glued text, joined.
    std::string text() const;
};

/// The live pipeline over recorded audio: detector -> engine -> glue, on a simulated real-time clock. Audio arrives
/// in 50 ms blocks as it would live; each engine call advances the clock by its measured time, while more audio
/// queues up. Idle time is skipped, so it runs faster than real time. Silence is added at the end so a talk that
/// runs to the end of the file still closes its clip.
/// @param samples The audio, 16 kHz mono.
/// @param config The speech detection settings.
/// @param engine The engine, its model loaded.
/// @param engine_audio If given, the engine hears this instead of samples, cut at the same times (the same length):
///                     e.g. the detector hears denoised audio and the engine the original (issue #51).
/// @param detectors The detectors (audio::Chain); nullptr stands for the built-in CFAR, made from config. Empty:
///                  the CFAR alone.
/// @param denoiser Cleans what the detectors hear, or nullptr.
/// @param denoise_clips The engine hears the cleaned audio too (denoiser only).
/// @return The clips, the CFAR's stats and traces (if it ran), and the times.
OfflineRun run_offline(const std::vector<float>& samples, const audio::CfarConfig& config, models::Engine& engine,
                       const std::vector<float>* engine_audio = nullptr, std::vector<audio::Detector*> detectors = {},
                       audio::Denoiser* denoiser = nullptr, bool denoise_clips = false);

/// The whole file as one clip, without the detector: for an engine that finds the speech itself (whisper's VAD).
/// @param samples The audio, 16 kHz mono.
/// @param engine The engine, its model loaded.
/// @return One clip, emitted when the engine is done; no cells or detector stats.
OfflineRun run_whole(const std::vector<float>& samples, models::Engine& engine);

/// @}

}  // namespace rty::pipeline
