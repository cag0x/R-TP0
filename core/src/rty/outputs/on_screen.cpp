/// @file
/// Implementation of rty/outputs/on_screen.h.
/// @ingroup host
#include "rty/outputs/on_screen.h"
#include <chrono>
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

bool SubtitleText::apply(const Result& r) {
    std::string before = text();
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
    } else if (!r.text.empty()) {  // final, or no flag: settled
        for (auto& [piece, ended] : split_sentences(r.text)) {
            if (!sentences_.empty() && sentences_.back().open && !paragraph_pending_) {
                sentences_.back().text += " " + piece;
                sentences_.back().open = !ended;
            } else {
                sentences_.push_back({piece, !ended, paragraph_pending_});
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

OnScreenOutput::OnScreenOutput(std::function<void(const std::string&)> show, std::function<void(bool)> set_visible,
                               const render::Style& style, Clock now)
    : text_(style.sentences),
      show_(std::move(show)),
      set_visible_(std::move(set_visible)),
      style_(style),
      now_(now ? std::move(now) : [] {
          return (int64_t)std::chrono::duration_cast<std::chrono::milliseconds>(
                     std::chrono::steady_clock::now().time_since_epoch())
              .count();
      }) {}

bool OnScreenOutput::start() {
    set_visible_(true);
    return true;
}

void OnScreenOutput::on_result(const Result& r) {
    text_.set_keep(style_.sentences);
    if (text_.apply(r)) show_(text_.text());
    last_change_ = now_();
}

void OnScreenOutput::tick() {
    if (style_.linger_ms <= 0 || text_.empty() || now_() - last_change_ < style_.linger_ms) return;
    if (text_.drop_oldest()) show_(text_.text());
    last_change_ = now_();  // the next sentence gets its own linger time
}

void OnScreenOutput::stop() { set_visible_(false); }

}  // namespace rty::outputs
