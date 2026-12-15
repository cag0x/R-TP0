/// @file
/// Implementation of rty/outputs/subtitle_text.h.
/// @ingroup core_text
#include "rty/outputs/subtitle_text.h"
#include <algorithm>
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

int64_t SubtitleText::new_audio(const Result& r) {
    if (r.end_ms <= r.start_ms) return -1;
    // Each clip of a stream ends later than the one before: if not, listening started again with a new stream.
    if (r.start_ms < last_start_ms_ || r.end_ms <= heard_until_ms_) last_start_ms_ = heard_until_ms_ = 0;
    return std::max<int64_t>(0, r.end_ms - std::max(r.start_ms, heard_until_ms_));
}

bool SubtitleText::apply(const Result& r) {
    std::string before = text();
    if (r.flags & RESULT_CLEAR) {
        sentences_.clear();
        partial_.clear();
        paragraph_pending_ = false;
        last_start_ms_ = heard_until_ms_ = 0;  // a device that came back starts a new stream
    }
    if (r.flags & RESULT_NEW_PARAGRAPH) {
        paragraph_pending_ = !sentences_.empty();
        if (!sentences_.empty()) sentences_.back().open = false;
    }
    if (r.flags & RESULT_PARTIAL) {
        partial_ = r.text;
        partial_heard_ms_ = new_audio(r);
    } else if (!r.text.empty()) {  // final, or no flag: settled
        const int64_t heard = new_audio(r);
        if (heard >= 0) {
            last_start_ms_ = r.start_ms;
            heard_until_ms_ = std::max(heard_until_ms_, r.end_ms);
        }
        for (auto& [piece, ended] : split_sentences(r.text)) {
            if (!sentences_.empty() && sentences_.back().open && !paragraph_pending_) {
                sentences_.back().text += " " + piece;
                sentences_.back().open = !ended;
                if (heard >= 0) sentences_.back().heard_ms = std::max<int64_t>(0, sentences_.back().heard_ms) + heard;
            } else {
                sentences_.push_back({piece, !ended, paragraph_pending_, heard});
                paragraph_pending_ = false;
            }
        }
        partial_.clear();
        while ((int)sentences_.size() > keep_) sentences_.erase(sentences_.begin());
    }
    return text() != before;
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

std::string SubtitleText::text() const {
    std::string out;
    // Every sentence on its own line(s) (user): a new one never re-wraps the lines above it.
    for (size_t i = 0; i < sentences_.size(); ++i) out += (i > 0 ? "\n" : "") + sentences_[i].text;
    bool continues = !sentences_.empty() && sentences_.back().open && !paragraph_pending_;
    if (!partial_.empty()) out += (out.empty() ? "" : continues ? " " : "\n") + partial_;
    return out;
}

}  // namespace rty::outputs
