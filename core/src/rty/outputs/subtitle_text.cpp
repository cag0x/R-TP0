/// @file
/// Implementation of rty/outputs/subtitle_text.h.
/// @ingroup core_text
#include "rty/outputs/subtitle_text.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace rty::outputs {

using namespace models;

/// Splits text into sentences. Only the last piece can be unended.
/// @param s The text.
/// @return The sentences: (text, whether it ended).
static std::vector<std::pair<std::string, bool>> split_sentences(const std::string& s) {
    std::vector<std::pair<std::string, bool>> out;
    std::string cur;
    auto flush = [&](bool ended) {
        size_t a = cur.find_first_not_of(' '), b = cur.find_last_not_of(' ');
        if (a != std::string::npos) out.push_back({cur.substr(a, b - a + 1), ended});
        cur.clear();
    };
    for (size_t i = 0; i < s.size();) {
        bool end = s[i] == '.' || s[i] == '!' || s[i] == '?';
        size_t len = 1;
        if (s.compare(i, 3, "\xE2\x80\xA6") == 0) end = true, len = 3;  // …
        cur.append(s, i, len);
        i += len;
        if (!end) continue;
        while (i < s.size() &&
               (s[i] == '.' || s[i] == '!' || s[i] == '?' || s[i] == '"' || s[i] == ')' || s[i] == '\'' || s[i] == ']'))
            cur += s[i++];
        if (i == s.size() || s[i] == ' ' || s[i] == '\n') flush(true);  // "3.5" or "e.g.x" isn't an end
    }
    flush(false);
    return out;
}

double unsure_stretch(double certainty, double middle, double steepness) {
    const double c = std::clamp(certainty, 0.0, 1.0);
    if (steepness <= 0) return 1 + 2 * (1 - c);
    auto s = [&](double x) { return 1 / (1 + std::exp(steepness * (x - middle))); };
    return 1 + 2 * (s(c) - s(1)) / (s(0) - s(1));
}

double count_words(const std::string& text) {
    double n = 0;
    bool in_word = false;
    for (size_t i = 0; i < text.size(); ++i) {
        const unsigned char b = (unsigned char)text[i];
        if (b == ' ' || b == '\n' || b == '\t') {
            in_word = false;
            continue;
        }
        // U+3000 to U+9FFF are 3 bytes, E3 80 80 to E9 BF BF: CJK stops and commas (E3 80 xx) end a word, and every
        // kana or CJK letter after them is half a word
        if (b >= 0xE3 && b <= 0xE9 && i + 2 < text.size()) {
            if (b > 0xE3 || (unsigned char)text[i + 1] >= 0x81) n += 0.5;
            in_word = false;
            i += 2;
            continue;
        }
        if ((b & 0xC0) == 0x80) continue;  // the rest of a letter
        if (!in_word) n += 1;
        in_word = true;
    }
    return n;
}

bool SubtitleText::apply(const Result& r) {
    size_t settled_before = 0, settled = 0;
    std::string before = text(&settled_before);
    const double certainty_before = partial_certainty_;
    if (r.flags & RESULT_CLEAR) {
        sentences_.clear();
        partial_.clear();
        paragraph_pending_ = false;
    }
    if (r.flags & RESULT_NEW_PARAGRAPH) {
        paragraph_pending_ = !sentences_.empty();
        if (!sentences_.empty()) sentences_.back().open = false;
    }
    if (r.flags & RESULT_PARTIAL) {
        partial_ = r.text;
        partial_certainty_ = r.confidence < 0 ? 1.0 : std::clamp((double)r.confidence, 0.0, 1.0);
    } else if (!r.text.empty()) {                                           // final, or no flag: settled
        const double sure = r.confidence < 0 ? 1.0 : (double)r.confidence;  // unknown (IPC `result`): as sure
        for (auto& [piece, ended] : split_sentences(r.text)) {
            if (!sentences_.empty() && sentences_.back().open && !paragraph_pending_) {
                sentences_.back().text += " " + piece;
                sentences_.back().open = !ended;
                sentences_.back().parts.push_back({count_words(piece), sure});
            } else {
                sentences_.push_back({piece, !ended, paragraph_pending_, next_id_++, {{count_words(piece), sure}}});
                paragraph_pending_ = false;
            }
        }
        partial_.clear();
        while (keep_ > 0 && (int)sentences_.size() > keep_) sentences_.erase(sentences_.begin());
    }
    return text(&settled) != before || settled != settled_before || partial_certainty_ != certainty_before;
}

int64_t SubtitleText::oldest_reading_ms(int wpm, double middle, double steepness) const {
    if (sentences_.empty() || wpm <= 0) return 0;
    double ms = 0;
    for (auto& [words, sure] : sentences_.front().parts)
        ms += words * 60000.0 / wpm * unsure_stretch(sure, middle, steepness);
    return std::clamp<int64_t>((int64_t)ms, READING_SHORTEST_MS, READING_LONGEST_MS);
}

bool SubtitleText::drop_oldest() {
    if (!sentences_.empty()) {
        sentences_.erase(sentences_.begin());
        if (!sentences_.empty()) sentences_.front().paragraph = false;
        return true;
    }
    if (partial_.empty()) return false;
    partial_.clear();
    return true;
}

std::string SubtitleText::text(size_t* settled) const {
    std::vector<std::pair<std::string, size_t>> lines;  // each with how much of it is settled
    for (auto& s : sentences_) lines.push_back({s.text, s.text.size()});
    bool continues = !sentences_.empty() && sentences_.back().open && !paragraph_pending_;
    for (auto& piece : split_sentences(partial_)) {  // as it will be once settled
        if (continues)
            lines.back().first += " " + piece.first;
        else
            lines.push_back({piece.first, 0});
        continues = false;
    }
    std::string out;
    size_t sure = 0;
    // Every sentence on its own line(s) (user): a new one never re-wraps the lines above it.
    for (size_t i = keep_ > 0 && lines.size() > (size_t)keep_ ? lines.size() - (size_t)keep_ : 0; i < lines.size();
         ++i) {
        if (!out.empty()) out += "\n";
        if (lines[i].second) sure = out.size() + lines[i].second;
        out += lines[i].first;
    }
    if (settled) *settled = sure;
    return out;
}

}  // namespace rty::outputs
