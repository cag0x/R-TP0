/// @file
/// Implementation of rty/core/cfar.h.
/// @ingroup core_audio
#include "rty/core/cfar.h"
#include <algorithm>
#include <cmath>
#include <deque>
#include <map>
#include <numeric>
#include "rty/core/audio_file.h"
#include "rty/core/trace.h"
#include "miniaudio.h"

namespace rty::audio {

/// The smallest-of detector's false-alarm probability (see cfar_alpha()).
/// @param half n, the reference cells on each side.
/// @param t T = alpha / n.
/// @return pfa_SO.
static double pfa_so(int half, double t) {
    double sum = 0, binom = 1;  // C(half-1+j, j)
    for (int j = 0; j < half; ++j) {
        sum += binom * std::pow(2 + t, -j);
        binom = binom * (half + j) / (j + 1);
    }
    return 2 * std::pow(2 + t, -half) * sum;
}

double cfar_alpha(CfarConfig::Method method, int n, int k, double pfa) {
    using M = CfarConfig::Method;
    if (method == M::CA) return n * (std::pow(pfa, -1.0 / n) - 1);
    int half = n / 2;
    auto pfa_of = [&](double a) {  // falls as alpha grows
        if (method == M::SO) return pfa_so(half, a / half);
        if (method == M::GO) return 2 * std::pow(1 + a / half, -half) - pfa_so(half, a / half);
        double p = 1;
        for (int i = 0; i < k; ++i) p *= (n - i) / (n - i + a);
        return p;
    };
    double lo = 0, hi = 1;
    while (pfa_of(hi) > pfa && hi < 1e12) hi *= 2;
    for (int i = 0; i < 200; ++i) {  // pfa_of falls as alpha grows: bisect
        double mid = (lo + hi) / 2;
        (pfa_of(mid) > pfa ? lo : hi) = mid;
    }
    return (lo + hi) / 2;
}

/// A power in decibels, never minus infinity.
/// @param power The power, relative to full scale.
/// @return It in dBFS.
static double db(double power) { return 10 * std::log10(power + 1e-12); }

/// The detector's state: the window of cells, and its stats.
struct CfarDetector::Impl {
    CfarConfig c;                             ///< the settings
    size_t cell_samples;                      ///< samples per cell
    int n;                                    ///< N, the reference cells of a full window
    int k;                                    ///< OS: the rank used, of N
    double alpha;                             ///< the threshold factor for a full window
    ma_hpf hpf;                               ///< the band filter's high pass, 300 Hz
    ma_lpf lpf;                               ///< the band filter's low pass, 3400 Hz
    std::vector<float> cell_audio;            ///< the cell being filled
    std::vector<float> filtered;              ///< cell_audio after the band filter
    std::deque<double> powers;                ///< the window: reference, guard, CUT, guard, reference
    long long decided = 0;                    ///< the CUT's index in the stream
    size_t cut = 0;                           ///< the CUT's place in powers: grows until the window behind it is full
    std::map<int, double> partial_alpha;      ///< alpha for the smaller N at the start of a stream, by N
    std::vector<CellTrace>* trace = nullptr;  ///< set_trace()'s list
    bool last_alarm = false;                  ///< the last cell's decision, to mark threshold crossings
    CfarStats stats;                          ///< what stats() returns

    /// A detector that has heard nothing yet.
    /// @param config Its settings.
    explicit Impl(const CfarConfig& config) : c(config) {
        cell_samples = (size_t)SAMPLE_RATE * c.cell_ms / 1000;
        n = 2 * c.reference_cells;
        k = std::clamp((int)std::lround(n * c.os_rank_percent / 100.0), 1, n);
        alpha = cfar_alpha(c.method, n, k, std::pow(10.0, -c.pfa_exponent));
        ma_hpf_config h = ma_hpf_config_init(ma_format_f32, 1, SAMPLE_RATE, 300, 2);
        ma_lpf_config l = ma_lpf_config_init(ma_format_f32, 1, SAMPLE_RATE, 3400, 2);
        ma_hpf_init(&h, nullptr, &hpf);
        ma_lpf_init(&l, nullptr, &lpf);
    }
    ~Impl() {
        ma_hpf_uninit(&hpf, nullptr);
        ma_lpf_uninit(&lpf, nullptr);
    }

    /// A cell is full: measures its power, then decides the CUT if the cells ahead of it are in.
    /// @param out The decision (1: speech, 0) is appended here.
    void cell_done(std::vector<float>& out) {
        filtered.resize(cell_audio.size());
        const float* measured = cell_audio.data();
        if (c.band_filter) {
            ma_hpf_process_pcm_frames(&hpf, filtered.data(), cell_audio.data(), cell_audio.size());
            ma_lpf_process_pcm_frames(&lpf, filtered.data(), filtered.data(), filtered.size());
            measured = filtered.data();
        }
        double power = 0;
        for (size_t i = 0; i < cell_audio.size(); ++i) power += (double)measured[i] * measured[i];
        powers.push_back(power / cell_audio.size());
        cell_audio.clear();

        // The CUT is decided as soon as the cells ahead of it are in. At the start of a stream the window behind it
        // is still filling: it uses the cells there are, with alpha for that smaller N, so no audio is skipped.
        if ((int)powers.size() - 1 - (int)cut < c.lead_cells()) return;
        int lead_ref = c.lead_reference();
        int lag_end = std::max(0, (int)cut - c.guard_cells);
        int lag_ref = std::max(0, lag_end - c.lag_reference());
        lag_ref = lag_end - lag_ref;  // cells behind the CUT in use
        std::vector<double> ref(powers.begin() + (lag_end - lag_ref), powers.begin() + lag_end);
        ref.insert(ref.end(), powers.begin() + cut + 1 + c.lead_guard(), powers.begin() + cut + 1 + c.lead_cells());
        int n_now = (int)ref.size();
        if (n_now == 0) {  // nothing to compare with yet (no look-ahead, first cell)
            if (trace) trace->push_back({(float)db(powers[cut]), -120.0f, false});
            out.push_back(0);
            advance();
            return;
        }
        double z, lag = std::accumulate(ref.begin(), ref.begin() + lag_ref, 0.0),
                  lead = std::accumulate(ref.begin() + lag_ref, ref.begin() + lag_ref + lead_ref, 0.0);
        lag = lag_ref ? lag / lag_ref : 0;
        lead = lead_ref ? lead / lead_ref : lag;  // nothing ahead: both sides are the past
        if (!lag_ref) lag = lead;
        if (c.method == CfarConfig::Method::CA) {
            z = (lead + lag) / 2;
        } else if (c.method == CfarConfig::Method::GO) {
            // shortcut: GO/SO's alpha assumes equal sides; with a short lead side their false-alarm rate is only
            // approximate. OS and CA don't care which side a cell is on.
            z = std::max(lead, lag);
        } else if (c.method == CfarConfig::Method::SO) {
            z = std::min(lead, lag);
        } else {
            int k_now = n_now == n ? k : std::clamp((int)std::lround(n_now * c.os_rank_percent / 100.0), 1, n_now);
            std::nth_element(ref.begin(), ref.begin() + (k_now - 1), ref.end());
            z = ref[k_now - 1];
        }
        double p = powers[cut], threshold = alpha_for(n_now) * z;
        bool alarm = p > threshold && db(p) > c.min_level_db;
        stats.cut_db = db(p);
        stats.threshold_db = db(threshold);
        stats.alarm = alarm;
        if (trace) trace->push_back({(float)stats.cut_db, (float)stats.threshold_db, alarm});
        if (alarm != last_alarm)  // threshold crossings, for tools/viewer
            rty::trace::event("cfar", (double)decided * c.cell_ms, alarm ? "up" : "down");
        last_alarm = alarm;
        ++stats.cells;
        stats.alarms += alarm;
        out.push_back(alarm ? 1 : 0);
        advance();
    }

    /// The next cell becomes the CUT; once the window behind it is full, the oldest cell leaves.
    void advance() {
        ++decided;
        if ((int)cut < c.lag_reference() + c.guard_cells) {
            ++cut;
        } else {
            powers.pop_front();
        }
    }

    /// The threshold factor for a window with fewer reference cells than N, worked out once per size.
    /// @param n_now The reference cells in use.
    /// @return alpha for them.
    double alpha_for(int n_now) {
        if (n_now == n) return alpha;
        auto& a = partial_alpha[n_now];
        if (a == 0) {
            int k_now = std::clamp((int)std::lround(n_now * c.os_rank_percent / 100.0), 1, n_now);
            a = cfar_alpha(c.method, n_now, k_now, std::pow(10.0, -c.pfa_exponent));
        }
        return a;
    }
};

CfarDetector::CfarDetector(const CfarConfig& config) : impl_(std::make_unique<Impl>(config)) {}
CfarDetector::~CfarDetector() = default;

void CfarDetector::reset(int cell_ms) {
    CfarConfig c = impl_->c;
    c.cell_ms = cell_ms;
    auto* trace = impl_->trace;
    impl_ = std::make_unique<Impl>(c);
    impl_->trace = trace;
}

void CfarDetector::feed(const float* samples, size_t count, std::vector<float>& speech) {
    Impl& d = *impl_;
    for (size_t i = 0; i < count; ++i) {
        d.cell_audio.push_back(samples[i]);
        if (d.cell_audio.size() == d.cell_samples) d.cell_done(speech);
    }
}

CfarStats CfarDetector::stats() const { return impl_->stats; }
void CfarDetector::set_trace(std::vector<CellTrace>* cells) { impl_->trace = cells; }

}  // namespace rty::audio
