#pragma once
/// @file
/// Which language the talk so far is in, from Whisper's guess for each clip. No model, so plugins/whisper/tests can
/// test it.
/// @ingroup plugin_whisper
#include <algorithm>
#include <cstddef>
#include <vector>

namespace rty::whisper {

/// A running average of the language probabilities: half the newest clip, half all before it. While someone talks the
/// same clip comes again and again, longer each time (issue #16): only its newest guess counts, or a few seconds of one
/// clip would outweigh the whole talk.
/// shortcut: equal weight for the newest clip and all before it; make it a setting if switches feel slow.
/// shortcut: a clip over 30 s (its start is cut off), or one padded by min_clip_ms in cells other than 20 ms, still
/// counts more than once; give process() the clip's id if that ever turns a talk's language.
class LanguageAverage {
public:
    /// Adds a clip's guess.
    /// @param samples The clip, 16 kHz mono.
    /// @param count Its sample count.
    /// @param probs Its probabilities, by Whisper's language id.
    /// @return The average, by language id.
    const std::vector<float>& add(const float* samples, size_t count, const std::vector<float>& probs) {
        if (average_.size() != probs.size()) average_.assign(probs.size(), 0.0f), before_ = average_;
        if (!continues(samples, count)) before_ = average_;
        last_.assign(samples, samples + count);
        for (size_t i = 0; i < probs.size(); ++i) average_[i] = 0.5f * before_[i] + 0.5f * probs[i];
        return average_;
    }
    /// Forgets the talk.
    void clear() { average_.clear(), last_.clear(); }

private:
    /// Whether a call has all the audio of the one before: the same clip, grown. Its end can also get earlier audio in
    /// front (ClipConfig::min_clip_ms), whole 20 ms cells of it.
    /// @param samples The clip.
    /// @param count Its sample count.
    /// @return True if so.
    bool continues(const float* samples, size_t count) const {
        if (last_.empty()) return false;
        for (size_t at = 0; at + last_.size() <= count; at += 320)
            if (std::equal(last_.begin(), last_.end(), samples + at)) return true;
        return false;
    }

    std::vector<float> average_;  ///< with the newest clip
    std::vector<float> before_;   ///< without it
    std::vector<float> last_;     ///< the last call's audio
};

}  // namespace rty::whisper
