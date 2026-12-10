/// @file
/// Implementation of transcript.h.
/// @ingroup plugin_transcriber
#include "transcript.h"
#include <algorithm>
#include <cstdio>

namespace rty::transcriber {

/// A result's text as one cue line: line breaks become spaces, ends trimmed.
/// @param s UTF-8.
/// @return One line.
static std::string one_line(std::string s) {
    std::replace(s.begin(), s.end(), '\n', ' ');
    std::replace(s.begin(), s.end(), '\r', ' ');
    size_t a = s.find_first_not_of(' '), b = s.find_last_not_of(' ');
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}

void Transcript::start(int64_t now_ms) {
    start_ = now_ms;
    last_stream_ms_ = -1;
    cues_.clear();
}

bool Transcript::on_result(const models::Result& r, int64_t now_ms) {
    if (!(r.flags & models::RESULT_FINAL)) return false;
    std::string line = one_line(r.text);
    if (line.empty()) return false;
    if (last_stream_ms_ < 0 || r.start_ms < last_stream_ms_)  // the first, or listening restarted: by the clock
        offset_ = std::max<int64_t>(now_ms - start_ - (r.end_ms - r.start_ms), 0) - r.start_ms;
    last_stream_ms_ = r.start_ms;
    Cue c{r.start_ms + offset_, r.end_ms + offset_, line};
    if (!cues_.empty()) c.start_ms = std::max(c.start_ms, cues_.back().end_ms);  // clips overlap: no cue does
    c.end_ms = std::max(c.end_ms, c.start_ms);
    cues_.push_back(c);
    return true;
}

std::string timestamp(int64_t ms, char decimal) {
    char out[32];
    snprintf(out, sizeof out, "%02lld:%02lld:%02lld%c%03lld", (long long)(ms / 3600000), (long long)(ms / 60000 % 60),
             (long long)(ms / 1000 % 60), decimal, (long long)(ms % 1000));
    return out;
}

std::string srt(const std::vector<Cue>& cues) {
    std::string out;
    for (size_t i = 0; i < cues.size(); ++i)
        out += std::to_string(i + 1) + "\n" + timestamp(cues[i].start_ms, ',') + " --> " +
               timestamp(cues[i].end_ms, ',') + "\n" + cues[i].text + "\n\n";
    return out;
}

std::string vtt(const std::vector<Cue>& cues) {
    std::string out = "WEBVTT\n\n";
    for (auto& c : cues) {
        std::string t = c.text;
        for (size_t at; (at = t.find("-->")) != std::string::npos;) t.replace(at, 3, "->");  // ends a cue's timing
        out += timestamp(c.start_ms, '.') + " --> " + timestamp(c.end_ms, '.') + "\n" + t + "\n\n";
    }
    return out;
}

std::string text(const std::vector<Cue>& cues) {
    std::string out;
    for (auto& c : cues) out += c.text + "\n";
    return out;
}

}  // namespace rty::transcriber
