#pragma once
/// @file
/// Gluing the texts of overlapping clips: the words a clip repeats from the one before are dropped.
#include <string>

namespace rty::text {

/// @addtogroup core_text
/// @{

/// Clips overlap a little, so a clip's text can start with the last words of the one before. Returns `next` without
/// them: the longest run of up to max_words words that ends `previous` and starts `next`, compared without case or
/// punctuation ("America," matches "america"). The clip's end cuts its last word, so Whisper often mishears it:
/// words of 4 letters or more match when they are alike ("desire" and "design"), and a run of 2 words or more may
/// end one word before `previous` does ("rudely at" then "rudely and").
/// @param previous The text before.
/// @param next The new text.
/// @param max_words The longest overlap looked for, in words.
/// @return next without the overlap.
std::string drop_overlap(const std::string& previous, const std::string& next, int max_words = 8);

/// How much of a growing clip's text is new.
/// @param before The clip's text at the update before, empty at the first.
/// @param now Its text now.
/// @return 1 (every word was there, in this order) to 255 (none was); 0 if now has no words.
/// shortcut: words end at white space, so a Chinese, Japanese or Thai sentence is one word and any change makes it 255;
/// compare letters there when a live engine writes them.
int changed(const std::string& before, const std::string& now);

/// Glues the texts of consecutive clips: an overlapped clip loses the words the previous text ended with.
class Gluer {
public:
    /// The next clip's text, glued on.
    /// @param text The clip's text.
    /// @param overlapped Whether the clip overlaps the one before.
    /// @return The text to show: without the words the previous text ended with, if it overlapped.
    std::string add(const std::string& text, bool overlapped) {
        std::string glued = overlapped ? drop_overlap(previous_, text) : text;
        if (!glued.empty()) previous_ = text;
        so_far_.clear();
        return glued;
    }

    /// A growing clip's text, glued on for now: the next add() doesn't know of it.
    /// @param text The clip's text so far.
    /// @param overlapped Whether the clip overlaps the one before.
    /// @return What add() would return.
    std::string preview(const std::string& text, bool overlapped) const {
        return overlapped ? drop_overlap(previous_, text) : text;
    }

    /// How unsure a growing clip's text is, for models::set_unsure(): changed() since the call before for this clip,
    /// so 255 at its first. add() ends the clip.
    /// @param text What preview() returned.
    /// @return 0 to 255.
    int unsure(const std::string& text) {
        int score = changed(so_far_, text);
        if (score) so_far_ = text;
        return score;
    }

private:
    std::string previous_;  ///< the last non-empty text added
    std::string so_far_;    ///< the growing clip's text at the last unsure()
};

/// @}

}  // namespace rty::text
