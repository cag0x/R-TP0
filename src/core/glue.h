#pragma once
#include <string>

namespace rty::text {

// Clips overlap a little, so a clip's text can start with the last words of the one before. Returns `next` without
// them: the longest run of up to max_words words that ends `previous` and starts `next`, compared without case or
// punctuation ("America," matches "america").
std::string drop_overlap(const std::string& previous, const std::string& next, int max_words = 8);

}  // namespace rty::text
