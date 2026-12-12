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

/// The detector's state: the window of cells, the clip being made, and its stats.
struct SpeechDetector::Impl {
    CfarConfig c;                                 ///< the settings
    size_t cell_samples;                          ///< samples per cell
    int n;                                        ///< N, the reference cells of a full window
    int k;                                        ///< OS: the rank used, of N
    double alpha;                                 ///< the threshold factor for a full window
    ma_hpf hpf;                                   ///< the band filter's high pass, 300 Hz
    ma_lpf lpf;                                   ///< the band filter's low pass, 3400 Hz
    std::vector<float> cell_audio;                ///< the cell being filled
    std::vector<float> filtered;                  ///< cell_audio after the band filter
    std::deque<double> powers;                    ///< the window: reference, guard, CUT, guard, reference
    std::deque<std::vector<float>> window_audio;  ///< the same cells' audio, so clips line up with decisions
    std::deque<std::vector<float>> backlog;       ///< cells before a clip starts, at most backlog_ms
    bool active = false;                          ///< a clip is being made
    Clip clip;                                    ///< the clip being made
    int clip_cells = 0;                           ///< cells in it, backlog not counted
    int quiet_cells = 0;                          ///< cells since its last alarm
    long long decided = 0;                        ///< the CUT's index in the stream
    size_t cut = 0;                           ///< the CUT's place in powers: grows until the window behind it is full
    std::map<int, double> partial_alpha;      ///< alpha for the smaller N at the start of a stream, by N
    std::vector<CellTrace>* trace = nullptr;  ///< set_trace()'s list
    bool last_alarm = false;                  ///< the last cell's decision, to mark threshold crossings
    int tail_in_backlog = 0;                  ///< cells at the front of the backlog that end the previous clip
    std::deque<std::vector<float>> history;   ///< the last min_clip_ms of cells, to lengthen short clips
    long long sent_end_ms = 0;                ///< where the last clip sent ends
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
    /// @param out Clips that end are appended here.
    void cell_done(std::vector<Clip>& out) {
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
        window_audio.push_back(std::move(cell_audio));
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
            segment(std::move(window_audio[cut]), false, out);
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
        segment(std::move(window_audio[cut]), alarm, out);
        advance();
        stats.in_clip = active;
    }

    /// The next cell becomes the CUT; once the window behind it is full, the oldest cell leaves.
    void advance() {
        ++decided;
        if ((int)cut < c.lag_reference() + c.guard_cells) {
            ++cut;
        } else {
            powers.pop_front();
            window_audio.pop_front();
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

    /// Sends the clip, unless it's too little speech, and starts a new one.
    /// @param out The clip is appended here.
    /// @return Its last overlap_ms, as cells, for the next clip; empty if it wasn't sent.
    std::deque<std::vector<float>> finish(std::vector<Clip>& out) {
        std::deque<std::vector<float>> tail;
        if (clip.speech_ms >= c.min_speech_ms) {
            // Too short: the cells before it, from history (which ends with the clip's own cells), go in front.
            int have = (int)(clip.samples.size() / cell_samples);
            int add = std::min(c.min_clip_ms / c.cell_ms - have, (int)history.size() - have);
            for (int i = 0; i < add; ++i) {
                auto& h = history[history.size() - have - 1 - i];
                clip.samples.insert(clip.samples.begin(), h.begin(), h.end());
            }
            if (add > 0) {
                clip.start_ms -= (long long)add * c.cell_ms;
                if (clip.start_ms < sent_end_ms) clip.overlapped = true;  // it repeats the last clip's end
            }
            size_t keep = std::min(clip.samples.size(), (size_t)(c.overlap_ms / c.cell_ms) * cell_samples);
            for (size_t at = clip.samples.size() - keep; at < clip.samples.size(); at += cell_samples)
                tail.emplace_back(clip.samples.begin() + at,
                                  clip.samples.begin() + std::min(at + cell_samples, clip.samples.size()));
            sent_end_ms = clip.start_ms + (long long)(clip.samples.size() / cell_samples) * c.cell_ms;
            out.push_back(std::move(clip));
        }
        clip = Clip();
        clip_cells = quiet_cells = 0;
        return tail;
    }

    /// One decided cell: the clip rules (backlog, post, max, min speech).
    /// @param audio The cell's audio.
    /// @param alarm Whether it's speech.
    /// @param out Clips that end are appended here.
    void segment(std::vector<float> audio, bool alarm, std::vector<Clip>& out) {
        if (c.min_clip_ms > 0) {
            history.push_back(audio);
            while ((int)history.size() * c.cell_ms > c.min_clip_ms) history.pop_front();
        }
        if (!active) {
            if (!alarm) {
                backlog.push_back(std::move(audio));
                while ((int)backlog.size() * c.cell_ms > c.backlog_ms) {
                    backlog.pop_front();
                    if (tail_in_backlog > 0) --tail_in_backlog;  // a long gap: the old clip's end falls out
                }
                return;
            }
            active = true;
            clip.start_ms = (decided - (long long)backlog.size()) * c.cell_ms;
            clip.overlapped = tail_in_backlog > 0;
            for (auto& b : backlog) clip.samples.insert(clip.samples.end(), b.begin(), b.end());
            backlog.clear();
            tail_in_backlog = 0;
        }
        clip.samples.insert(clip.samples.end(), audio.begin(), audio.end());
        ++clip_cells;
        if (alarm) {
            clip.speech_ms += c.cell_ms;
            clip.speech_end_ms = (decided + 1) * c.cell_ms;
            quiet_cells = 0;
        } else {
            ++quiet_cells;
        }
        if (quiet_cells * c.cell_ms >= c.post_ms) {
            active = false;
            backlog = finish(out);  // the end of this clip starts the next, if it comes before the backlog moves on
            tail_in_backlog = (int)backlog.size();
        } else if (clip_cells * c.cell_ms >= c.max_ms) {
            clip.talk_continues = true;
            auto tail = finish(out);  // still active: the talk goes on in a new clip, starting with this one's end
            clip.start_ms = (decided + 1 - (long long)tail.size()) * c.cell_ms;
            clip.overlapped = !tail.empty();
            for (auto& t : tail) clip.samples.insert(clip.samples.end(), t.begin(), t.end());
        }
    }
};

SpeechDetector::SpeechDetector(const CfarConfig& config) : impl_(std::make_unique<Impl>(config)) {}
SpeechDetector::~SpeechDetector() = default;

void SpeechDetector::feed(const float* samples, size_t count, std::vector<Clip>& out) {
    Impl& d = *impl_;
    for (size_t i = 0; i < count; ++i) {
        d.cell_audio.push_back(samples[i]);
        if (d.cell_audio.size() == d.cell_samples) d.cell_done(out);
    }
}

CfarStats SpeechDetector::stats() const { return impl_->stats; }
void SpeechDetector::set_trace(std::vector<CellTrace>* cells) { impl_->trace = cells; }

}  // namespace rty::audio
