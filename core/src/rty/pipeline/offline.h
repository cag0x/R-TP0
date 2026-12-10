#pragma once
#include <string>
#include <vector>
#include "rty/core/cfar.h"
#include "rty/core/trace.h"
#include "rty/models/engine.h"

namespace rty::pipeline {

// One clip of an offline run. Times are ms on the simulated clock, which starts with the audio.
struct ClipRun {
    long long start_ms = 0, end_ms = 0;  // the clip's audio
    long long speech_end_ms = 0;         // its last alarm cell's end
    int speech_ms = 0;
    bool overlapped = false, continues = false;
    double compute_ms = 0;  // the engine's time for it
    double emit_ms = 0;     // when its text would show: latency after the talk = emit_ms - speech_end_ms
    std::string text;       // the engine's
    std::string glued;      // without the words repeated from the previous clip: what is shown
};

struct OfflineRun {
    std::vector<ClipRun> clips;
    audio::CfarStats stats;
    std::vector<audio::CellTrace> cells;  // every decided cell, for plotting
    std::vector<trace::Mark> marks;       // debug marks from the detector and the engine (Host::trace_*)
    double audio_ms = 0, compute_ms = 0;
    std::string text() const;  // every glued text, joined
};

// The live pipeline over recorded audio: detector -> engine -> glue, on a simulated real-time clock. Audio arrives
// in 50 ms blocks as it would live; each engine call advances the clock by its measured time, while more audio
// queues up. Idle time is skipped, so it runs faster than real time. Silence is added at the end so a talk that
// runs to the end of the file still closes its clip.
OfflineRun run_offline(const std::vector<float>& samples, const audio::CfarConfig& config, models::Engine& engine);

}  // namespace rty::pipeline
