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

/// Whether two words are the same, or alike enough to be one word heard twice: 4 letters or more each, and their
/// longest common subsequence more than 60% of their letters (2 * common / (a + b); "desire" and "design": 0.67).
/// @param a A word's key.
/// @param b Another word's key.
/// @return Whether they count as the same word.
static bool alike(const std::string& a, const std::string& b) {
    if (a == b) return true;
    if (a.size() < 4 || b.size() < 4) return false;
    std::vector<size_t> row(b.size() + 1, 0);
    for (char ca : a)
        for (size_t j = 0, diag = 0; j < b.size(); ++j) {
            size_t up = row[j + 1];
            row[j + 1] = ca == b[j] ? diag + 1 : std::max(up, row[j]);
            diag = up;
        }
    return 10 * 2 * row.back() > 6 * (a.size() + b.size());
}

std::string drop_overlap(const std::string& previous, const std::string& next, int max_words) {
    auto a = words(previous), b = words(next);
    auto same = [](const Word& x, const Word& y) { return alike(x.key, y.key); };
    for (size_t skip = 0; skip <= 1 && skip < a.size(); ++skip) {  // skip: a misheard last word of previous
        auto end = a.end() - skip;
        for (int n = std::min({max_words, (int)(a.size() - skip), (int)b.size()}); n >= (skip ? 2 : 1); --n) {
            if (!std::equal(end - n, end, b.begin(), same)) continue;
            size_t cut = b[n - 1].end;
            while (cut < next.size() && std::isspace((unsigned char)next[cut])) ++cut;
            return next.substr(cut);
        }
    }
    return next;
}

}  // namespace rty::text
