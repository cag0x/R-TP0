#pragma once
/// @file
/// The speech detector: a CFAR detector over the audio's power, and the clips of speech it cuts for the engine.
#include <algorithm>
#include <memory>
#include <vector>
#include "rty/core/clips.h"
#include "rty/core/speech.h"

namespace rty::audio {

/// @addtogroup core_audio
/// @{

/// Speech detection with a radar-style CFAR detector over fixed-width cells of audio power, and the clips it makes.
/// Around the cell under test (CUT): guard cells, then reference cells whose powers estimate the noise; the cell is
/// speech when its power exceeds alpha times that estimate, alpha set by the false-alarm rate. Cells after the CUT
/// delay every decision, so at most lookahead_ms of the window lies ahead of it (its guard cells first, then reference
/// cells); the rest of the 2 x reference_cells reference cells lie behind it, where they cost no delay.
struct CfarConfig : ClipConfig {
    /// CA: cell averaging (mean of both sides). GO / SO: greatest-of / smallest-of the two sides' means.
    /// OS: ordered statistic, the k-th smallest reference cell.
    enum class Method {
        CA,  ///< cell averaging
        GO,  ///< greatest-of
        SO,  ///< smallest-of
        OS,  ///< ordered statistic
    };
    Method method = Method::OS;  ///< the only one that held on syllable-like test audio (test_cfar)
    int guard_cells = 3;         ///< per side of the cell under test
    int reference_cells = 25;    ///< N = 2 x this, split between the two sides by lookahead_ms
    int lookahead_ms = 200;      ///< most of the window ahead of the CUT: the detector's delay (user: 200 at most)
    int pfa_exponent = 3;        ///< Pfa = 10^-pfa_exponent
    int os_rank_percent = 25;    ///< OS: the k-th smallest reference cell, k = this % of N; low = from the pauses
    int min_level_db = -50;      ///< dBFS a cell must also exceed
    bool band_filter = true;     ///< 300-3400 Hz before measuring power
    bool by_voice = true;        ///< a voice detector plugin decides what is speech, if one is loaded (#173)

    /// The window ahead of the CUT: lead guard cells, then lead reference cells. Behind it: guard_cells, then the rest.
    /// @return How many cells of the window lie ahead of the CUT.
    int lead_cells() const { return std::min(lookahead_ms / cell_ms, guard_cells + reference_cells); }
    /// @return How many guard cells lie ahead of the CUT.
    int lead_guard() const { return std::min(guard_cells, lead_cells()); }
    /// @return How many reference cells lie ahead of the CUT.
    int lead_reference() const { return lead_cells() - lead_guard(); }
    /// @return How many reference cells lie behind the CUT.
    int lag_reference() const { return 2 * reference_cells - lead_reference(); }
    /// @return The detector's delay: how far behind the newest audio a decision is made.
    int delay_ms() const { return lead_cells() * cell_ms; }
};

/// alpha (the threshold over the noise estimate) for N reference cells and false-alarm probability pfa, for noise
/// power that's exponentially distributed (radar's square-law detector):
/// CA: N (pfa^(-1/N) - 1). OS (k-th smallest): solves pfa = prod_{i=0}^{k-1} (N-i)/(N-i+alpha).
/// GO / SO, with n = N/2 cells a side and T = alpha / n: solves (Weiss 1982; Gandhi & Kassam 1988)
///   pfa_SO = 2 (2+T)^-n sum_{j=0}^{n-1} C(n-1+j, j) (2+T)^-j,   pfa_GO = 2 (1+T)^-n - pfa_SO.
/// @param method The CFAR method.
/// @param n N, the number of reference cells.
/// @param k OS only: the rank of the reference cell used.
/// @param pfa The false-alarm probability.
/// @return alpha.
double cfar_alpha(CfarConfig::Method method, int n, int k, double pfa);

/// What the detector is doing now, for the debug window.
struct CfarStats {
    double cut_db = -120;        ///< the last cell decided (dBFS)
    double threshold_db = -120;  ///< its threshold (dBFS)
    bool alarm = false;          ///< whether that cell was speech
    bool in_clip = false;        ///< whether a clip is being made
    long long cells = 0;         ///< cells decided so far
    long long alarms = 0;        ///< of which speech
};

/// One decided cell, for plotting the detector (r-tp0-bench --trace). Cell i covers [i, i+1) x cell_ms of the stream.
struct CellTrace {
    float power_db;      ///< the cell's band power (dBFS)
    float threshold_db;  ///< its threshold (dBFS); -120 when there was none
    bool alarm;          ///< whether it was speech
};

/// The CFAR as a Detector: one decision per cell, cell_ms wide (CfarConfig::cell_ms until reset() says otherwise),
/// delay_ms() after the cell's audio.
class CfarDetector : public Detector {
public:
    /// A detector that has heard nothing yet.
    /// @param config Its settings; the clip rules in it aren't used.
    explicit CfarDetector(const CfarConfig& config);
    ~CfarDetector() override;
    CfarDetector(const CfarDetector&) = delete;             ///< detectors don't copy
    CfarDetector& operator=(const CfarDetector&) = delete;  ///< detectors don't copy

    /// Starts over with cells cell_ms wide.
    /// @param cell_ms The cell width.
    void reset(int cell_ms) override;
    /// Hears the next audio.
    /// @param samples 16 kHz mono samples.
    /// @param count How many.
    /// @param speech 1 (speech) or 0 per cell decided is appended here.
    void feed(const float* samples, size_t count, std::vector<float>& speech) override;
    /// What the detector is doing now.
    /// @return Its state after the last feed(); in_clip is always false (the clip rules aren't here).
    CfarStats stats() const;
    /// Records every decided cell, for plotting.
    /// @param cells The cells are appended here, in order; nullptr stops.
    void set_trace(std::vector<CellTrace>* cells);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;  ///< the detector's state
};

/// Passes a detector's answers on and counts them, for the log's line every second.
class Tally : public Detector {
public:
    /// @param of The detector, or nullptr (then it must never be fed).
    explicit Tally(Detector* of) : of_(of) {}
    void reset(int cell_ms) override {
        if (of_) of_->reset(cell_ms);
    }
    void feed(const float* samples, size_t count, std::vector<float>& speech) override {
        size_t at = speech.size();
        of_->feed(samples, count, speech);
        for (; at < speech.size(); ++at) {
            ++cells;
            yes += speech[at] >= 0.5f;
            surest = std::max(surest, speech[at]);
        }
    }
    /// Starts counting afresh.
    void clear() { surest = 0, cells = yes = 0; }
    float surest = 0;  ///< the surest answer since clear()
    int cells = 0;     ///< cells answered since then
    int yes = 0;       ///< of those, the ones called speech

private:
    Detector* of_;  ///< not owned
};

/// The speech detector: audio in, clips of speech out (see CfarConfig). A Chain of one detector: the CFAR (loudness),
/// or a voice detector plugin (#173). Both hear the audio when there is a voice detector; the one that doesn't decide
/// is only counted, for the log.
class SpeechDetector {
public:
    /// A detector that has heard nothing yet.
    /// @param config Its settings.
    /// @param voice A voice detector, or nullptr; not owned, must outlive this.
    /// @param voice_decides The voice detector decides what is speech; else the CFAR does.
    explicit SpeechDetector(const CfarConfig& config, Detector* voice = nullptr, bool voice_decides = false)
        : cfar_(config),
          loud_(&cfar_),
          voice_(voice),
          counted_(!voice          ? nullptr
                   : voice_decides ? &loud_
                                   : &voice_),
          chain_(config, {voice && voice_decides ? static_cast<Detector*>(&voice_) : &loud_}) {
        if (counted_) counted_->reset(config.cell_ms);
    }

    /// Feeds the next audio.
    /// @param samples 16 kHz mono samples.
    /// @param count How many.
    /// @param out Clips finished by this audio are appended here.
    void feed(const float* samples, size_t count, std::vector<Clip>& out) {
        samples = finite_samples(samples, count, finite_);
        if (counted_) {
            std::vector<float> unused;
            counted_->feed(samples, count, unused);
        }
        chain_.feed(samples, count, out);
    }
    /// What the detector is doing now.
    /// @return Its state after the last feed().
    CfarStats stats() const {
        CfarStats s = cfar_.stats();
        s.in_clip = chain_.in_clip();
        return s;
    }
    /// The clip being made, as far as it got.
    /// @return Chain::growing(), until the next feed().
    const Clip* growing() const { return chain_.growing(); }
    /// Short clips.
    /// @param on See ClipMaker::shorten().
    void shorten(bool on) { chain_.shorten(on); }
    /// Records every decided cell, for plotting.
    /// @param cells The cells are appended here, in order; nullptr stops.
    void set_trace(std::vector<CellTrace>* cells) { cfar_.set_trace(cells); }
    /// The CFAR's answers, counted.
    /// @return Them.
    Tally& loud() { return loud_; }
    /// The voice detector's answers, counted; none without one.
    /// @return Them.
    Tally& voice() { return voice_; }

private:
    CfarDetector cfar_;          ///< loudness
    Tally loud_;                 ///< cfar_, counted
    Tally voice_;                ///< the voice detector, counted
    Tally* counted_;             ///< the one that doesn't decide: it runs only to be counted
    Chain chain_;                ///< the clip rules, fed by the one that decides
    std::vector<float> finite_;  ///< the audio with NaN and Inf made silent, when it had any
};

/// @}

}  // namespace rty::audio
