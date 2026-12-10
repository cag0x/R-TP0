#pragma once
#include <algorithm>
#include <memory>
#include <vector>

namespace rty::audio {

// Speech detection with a radar-style CFAR detector over fixed-width cells of audio power, and the clips it makes.
// Around the cell under test (CUT): guard cells, then reference cells whose powers estimate the noise; the cell is
// speech when its power exceeds alpha times that estimate, alpha set by the false-alarm rate. Cells after the CUT
// delay every decision, so at most lookahead_ms of the window lies ahead of it (its guard cells first, then reference
// cells); the rest of the 2 x reference_cells reference cells lie behind it, where they cost no delay.
struct CfarConfig {
    // CA: cell averaging (mean of both sides). GO / SO: greatest-of / smallest-of the two sides' means.
    // OS: ordered statistic, the k-th smallest reference cell.
    enum class Method { CA, GO, SO, OS };
    Method method = Method::OS;  // the only one that held on syllable-like test audio (test_cfar)
    int cell_ms = 20;            // cell width
    int guard_cells = 3;         // per side of the cell under test
    int reference_cells = 25;    // N = 2 x this, split between the two sides by lookahead_ms
    int lookahead_ms = 200;      // most of the window ahead of the CUT: the detector's delay (user: 200 at most)
    int pfa_exponent = 3;        // Pfa = 10^-pfa_exponent
    int os_rank_percent = 25;    // OS: the k-th smallest reference cell, k = this % of N; low = from the pauses
    int min_level_db = -50;      // dBFS a cell must also exceed
    bool band_filter = true;     // 300-3400 Hz before measuring power
    int backlog_ms = 1000;       // audio before the first alarm, put at the start of a clip
    int post_ms = 500;           // audio after the last alarm; an alarm within it continues the clip (user: 500)
    int max_ms = 5000;           // longest clip, backlog not counted; talk goes on in the next clip
    int min_speech_ms = 300;     // clips with less alarm time are dropped
    int overlap_ms = 500;        // a clip's end, kept to start the next one when the audio runs on (for gluing)

    // The window ahead of the CUT: lead guard cells, then lead reference cells. Behind it: guard_cells, then the rest.
    int lead_cells() const { return std::min(lookahead_ms / cell_ms, guard_cells + reference_cells); }
    int lead_guard() const { return std::min(guard_cells, lead_cells()); }
    int lead_reference() const { return lead_cells() - lead_guard(); }
    int lag_reference() const { return 2 * reference_cells - lead_reference(); }
    int delay_ms() const { return lead_cells() * cell_ms; }
};

// alpha (the threshold over the noise estimate) for N reference cells and false-alarm probability pfa, for noise
// power that's exponentially distributed (radar's square-law detector):
// CA: N (pfa^(-1/N) - 1). OS (k-th smallest): solves pfa = prod_{i=0}^{k-1} (N-i)/(N-i+alpha).
// GO / SO, with n = N/2 cells a side and T = alpha / n: solves (Weiss 1982; Gandhi & Kassam 1988)
//   pfa_SO = 2 (2+T)^-n sum_{j=0}^{n-1} C(n-1+j, j) (2+T)^-j,   pfa_GO = 2 (1+T)^-n - pfa_SO.
double cfar_alpha(CfarConfig::Method method, int n, int k, double pfa);

struct Clip {
    std::vector<float> samples;   // 16 kHz mono
    int speech_ms = 0;            // time in alarm
    long long start_ms = 0;       // where it starts in the audio fed so far
    long long speech_end_ms = 0;  // where its last alarm cell ends: the talk's end, for latency
    bool talk_continues = false;  // cut at max_ms: the next clip carries on the same talk
    bool overlapped = false;      // starts with the end of the previous clip: its text may repeat words
};

struct CfarStats {
    double cut_db = -120, threshold_db = -120;  // the last cell decided, and its threshold (dBFS)
    bool alarm = false, in_clip = false;
    long long cells = 0, alarms = 0;
};

// One decided cell, for plotting the detector (r-tp0-bench --trace). Cell i covers [i, i+1) x cell_ms of the stream.
struct CellTrace {
    float power_db, threshold_db;  // the cell's band power and its threshold (dBFS); -120 when there was none
    bool alarm;
};

class SpeechDetector {
public:
    explicit SpeechDetector(const CfarConfig& config);
    ~SpeechDetector();
    SpeechDetector(const SpeechDetector&) = delete;
    SpeechDetector& operator=(const SpeechDetector&) = delete;

    void feed(const float* samples, size_t count, std::vector<Clip>& out);  // 16 kHz mono
    CfarStats stats() const;
    void set_trace(std::vector<CellTrace>* cells);  // appends every decided cell, in order; nullptr stops

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace rty::audio
