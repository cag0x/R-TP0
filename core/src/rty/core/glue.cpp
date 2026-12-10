/// @file
/// Implementation of rty/core/glue.h.
/// @ingroup core_text
#include "rty/core/glue.h"
#include <algorithm>
#include <cctype>
#include <vector>

namespace rty::text {

/// A word of a text, as drop_overlap() compares it.
struct Word {
    std::string key;  ///< lower case, letters and digits only
    size_t end;       ///< where it ends in the original text
};

/// Splits a text into words at white space.
/// @param s The text.
/// @return Its words, in order.
static std::vector<Word> words(const std::string& s) {
    std::vector<Word> out;
    for (size_t i = 0; i < s.size();) {
        while (i < s.size() && std::isspace((unsigned char)s[i])) ++i;
        size_t start = i;
        while (i < s.size() && !std::isspace((unsigned char)s[i])) ++i;
        std::string key;
        for (size_t j = start; j < i; ++j)
            if (std::isalnum((unsigned char)s[j]) || (unsigned char)s[j] >= 0x80)  // keep UTF-8 letters as they are
                key += (char)std::tolower((unsigned char)s[j]);
        if (!key.empty()) out.push_back({key, i});
    }
    return out;
}

std::string drop_overlap(const std::string& previous, const std::string& next, int max_words) {
    auto a = words(previous), b = words(next);
    for (int n = std::min({max_words, (int)a.size(), (int)b.size()}); n > 0; --n) {
        auto same = [](const Word& x, const Word& y) { return x.key == y.key; };
        if (!std::equal(a.end() - n, a.end(), b.begin(), same)) continue;
        size_t cut = b[n - 1].end;
        while (cut < next.size() && std::isspace((unsigned char)next[cut])) ++cut;
        return next.substr(cut);
    }
    return next;
}

}  // namespace rty::text
