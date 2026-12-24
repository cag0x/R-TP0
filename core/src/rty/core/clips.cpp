/// @file
/// Implementation of rty/core/clips.h.
/// @ingroup core_audio
#include "rty/core/clips.h"
#include <algorithm>
#include <cmath>
#include <deque>
#include "rty/core/audio_file.h"

namespace rty::audio {

/// The clip rules' state: the clip being made, the audio before it, and the end of the last one sent.
struct ClipMaker::Impl {
    ClipConfig c;                            ///< the rules
    ClipConfig set;                          ///< the rules as configured, without shorten()
    size_t cell_samples;                     ///< samples per cell
    long long decided = 0;                   ///< the index of the cell being handled
    bool active = false;                     ///< a clip is being made
    Clip clip;                               ///< the clip being made
    int quiet_cells = 0;                     ///< cells since its last alarm
    std::deque<std::vector<float>> backlog;  ///< cells before a clip starts, at most backlog_ms
    int tail_in_backlog = 0;                 ///< cells at the front of the backlog that end the previous clip
    std::deque<std::vector<float>> history;  ///< the last min_clip_ms of cells, to lengthen short clips
    long long sent_end_ms = 0;               ///< where the last clip sent ends
    bool after_cut = false;                  ///< the clip being made carries on a talk cut at max_ms
    bool tail_sent = false;                  ///< finish()'s tail ends a clip sent, not one dropped

    /// Rules that have had no cells yet.
    /// @param config The rules.
    explicit Impl(const ClipConfig& config)
        : c(config), set(config), cell_samples((size_t)SAMPLE_RATE * c.cell_ms / 1000) {}

    /// Sends the clip, unless it's too little speech, and starts a new one.
    /// @param out The clip is appended here.
    /// @return Its last overlap_ms, as cells, for the next clip; if it wasn't sent, its last backlog_ms: the audio
    /// just before the next speech, which a dropped cough or click mustn't take away from it (#225). tail_sent says
    /// which.
    std::deque<std::vector<float>> finish(std::vector<Clip>& out) {
        std::deque<std::vector<float>> tail;
        auto last = [&](int ms) {  // the clip's last ms, as cells
            size_t keep = std::min(clip.samples.size(), (size_t)(ms / c.cell_ms) * cell_samples);
            for (size_t at = clip.samples.size() - keep; at < clip.samples.size(); at += cell_samples)
                tail.emplace_back(clip.samples.begin() + at,
                                  clip.samples.begin() + std::min(at + cell_samples, clip.samples.size()));
        };
        tail_sent = false;
        // A talk's last words after a cut are sent however few (issue #220); min_speech_ms over max_ms would drop all.
        if (clip.speech_ms >= std::min(c.min_speech_ms, c.max_ms) || (after_cut && clip.speech_ms > 0)) {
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
            last(c.overlap_ms);
            tail_sent = true;
            sent_end_ms = clip.start_ms + (long long)(clip.samples.size() / cell_samples) * c.cell_ms;
            out.push_back(std::move(clip));
        } else {
            last(c.backlog_ms);
        }
        clip = Clip();
        quiet_cells = 0;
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
        if (alarm) {
            clip.speech_ms += c.cell_ms;
            clip.speech_end_ms = (decided + 1) * c.cell_ms;
            quiet_cells = 0;
        } else {
            ++quiet_cells;
        }
        if (!alarm && quiet_cells * c.cell_ms >= c.post_ms) {  // only quiet ends it: After speech 0 ms too (#224)
            active = false;
            backlog = finish(out);
            after_cut = false;  // the end of this clip starts the next, if it comes before the backlog moves on
            tail_in_backlog = tail_sent ? (int)backlog.size() : 0;
        } else if ((int)(clip.samples.size() / cell_samples) * c.cell_ms >= c.max_ms) {
            // The sound before speech counts too: no clip is longer than max_ms, so none over whisper's 30 s (#247).
            clip.talk_continues = true;
            auto tail = finish(out);  // still active: the talk goes on in a new clip, starting with this one's end
            after_cut = true;
            clip.start_ms = (decided + 1 - (long long)tail.size()) * c.cell_ms;
            clip.overlapped = tail_sent && !tail.empty();
            for (auto& t : tail) clip.samples.insert(clip.samples.end(), t.begin(), t.end());
        }
    }
};

ClipMaker::ClipMaker(const ClipConfig& config) : impl_(std::make_unique<Impl>(config)) {}
ClipMaker::~ClipMaker() = default;

void ClipMaker::cell(std::vector<float> audio, bool speech, std::vector<Clip>& out) {
    impl_->segment(std::move(audio), speech, out);
    ++impl_->decided;
}

bool ClipMaker::in_clip() const { return impl_->active; }

const Clip* ClipMaker::growing() const {
    return impl_->active && impl_->clip.speech_ms >= impl_->c.min_speech_ms ? &impl_->clip : nullptr;
}

void ClipMaker::shorten(bool on) {
    const ClipConfig usual;
    impl_->c.post_ms = on && impl_->set.post_ms == usual.post_ms ? 500 : impl_->set.post_ms;
    impl_->c.max_ms = on && impl_->set.max_ms == usual.max_ms ? 5000 : impl_->set.max_ms;
}

/// The chain's state: the audio waiting for the detectors' decisions on it.
struct Chain::Impl {
    std::vector<Detector*> detectors;          ///< not owned
    Denoiser* denoiser;                        ///< not owned; may be null
    bool denoise_clips;                        ///< the clips get the cleaned audio
    ClipMaker clips;                           ///< the clip rules
    size_t cell_samples;                       ///< samples per cell
    size_t skip = 0;                           ///< the denoiser's delay still to drop from its output
    std::deque<float> clip_audio;              ///< the clips' audio from the first undecided cell on
    std::vector<std::deque<float>> decisions;  ///< per detector, its decisions not used yet
    std::vector<float> cleaned;                ///< the denoiser's output, kept to reuse its memory
    std::vector<float> finite;                 ///< the input with NaN and Inf made silent, when it had any
    std::vector<float> speech;                 ///< a detector's decisions, kept to reuse their memory

    /// See Chain::Chain().
    /// @param config The clip rules.
    /// @param detectors The detectors.
    /// @param denoiser The denoiser, or nullptr.
    /// @param denoise_clips The clips get the cleaned audio.
    Impl(const ClipConfig& config, std::vector<Detector*> detectors, Denoiser* denoiser, bool denoise_clips)
        : detectors(std::move(detectors)),
          denoiser(denoiser),
          denoise_clips(denoise_clips && denoiser),
          clips(config),
          cell_samples((size_t)SAMPLE_RATE * config.cell_ms / 1000),
          decisions(this->detectors.size()) {}
};

Chain::Chain(const ClipConfig& config, std::vector<Detector*> detectors, Denoiser* denoiser, bool denoise_clips)
    : impl_(std::make_unique<Impl>(config, std::move(detectors), denoiser, denoise_clips)) {
    for (Detector* d : impl_->detectors) d->reset(config.cell_ms);
    if (denoiser) {
        denoiser->reset();
        impl_->skip = denoiser->delay_samples();
    }
}

Chain::~Chain() = default;

const float* finite_samples(const float* samples, size_t count, std::vector<float>& copy) {
    if (std::all_of(samples, samples + count, [](float s) { return std::isfinite(s); })) return samples;
    copy.assign(samples, samples + count);
    for (float& s : copy)
        if (!std::isfinite(s)) s = 0;
    return copy.data();
}

void Chain::feed(const float* samples, size_t count, std::vector<Clip>& out) {
    Impl& d = *impl_;
    samples = finite_samples(samples, count, d.finite);  // a driver's bad sample
    const float* heard = samples;                        // what the detectors hear
    size_t heard_count = count;
    if (d.denoiser) {
        d.cleaned.clear();
        d.denoiser->process(samples, count, d.cleaned);
        for (float& s : d.cleaned)  // a plugin's
            if (!std::isfinite(s)) s = 0;
        size_t drop = std::min(d.skip, d.cleaned.size());  // its delay: the start of its output is silence
        d.skip -= drop;
        heard = d.cleaned.data() + drop;
        heard_count = d.cleaned.size() - drop;
    }
    if (d.denoise_clips)
        d.clip_audio.insert(d.clip_audio.end(), heard, heard + heard_count);
    else
        d.clip_audio.insert(d.clip_audio.end(), samples, samples + count);
    for (size_t i = 0; i < d.detectors.size(); ++i) {
        d.speech.clear();
        d.detectors[i]->feed(heard, heard_count, d.speech);
        d.decisions[i].insert(d.decisions[i].end(), d.speech.begin(), d.speech.end());
    }
    // A cell is decided once every detector has spoken on it: speech if any says so.
    while (d.clip_audio.size() >= d.cell_samples &&
           std::none_of(d.decisions.begin(), d.decisions.end(), [](auto& q) { return q.empty(); })) {
        bool speech = false;
        for (auto& q : d.decisions) {
            speech |= q.front() >= 0.5f;
            q.pop_front();
        }
        std::vector<float> cell(d.clip_audio.begin(), d.clip_audio.begin() + (long)d.cell_samples);
        d.clip_audio.erase(d.clip_audio.begin(), d.clip_audio.begin() + (long)d.cell_samples);
        d.clips.cell(std::move(cell), speech, out);
    }
}

bool Chain::in_clip() const { return impl_->clips.in_clip(); }

const Clip* Chain::growing() const { return impl_->clips.growing(); }

void Chain::shorten(bool on) { impl_->clips.shorten(on); }

}  // namespace rty::audio
