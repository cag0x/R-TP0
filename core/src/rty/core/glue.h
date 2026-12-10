#pragma once
#include <string>

namespace rty::text {

// Clips overlap a little, so a clip's text can start with the last words of the one before. Returns `next` without
// them: the longest run of up to max_words words that ends `previous` and starts `next`, compared without case or
// punctuation ("America," matches "america").
std::string drop_overlap(const std::string& previous, const std::string& next, int max_words = 8);

// Glues the texts of consecutive clips: an overlapped clip loses the words the previous text ended with.
class Gluer {
public:
    std::string add(const std::string& text, bool overlapped) {
        std::string glued = overlapped ? drop_overlap(previous_, text) : text;
        if (!glued.empty()) previous_ = text;
        return glued;
    }

private:
    std::string previous_;
};

}  // namespace rty::text
