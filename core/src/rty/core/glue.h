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
        return glued;
    }

private:
    std::string previous_;  ///< the last non-empty text added
};

/// @}

}  // namespace rty::text
