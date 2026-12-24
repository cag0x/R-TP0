/// @file
/// Implementation of chatbox.h.
/// @ingroup plugin_vrchat_osc
#include "chatbox.h"
#include <utility>
#include <vector>
#include "rty/core/utf8.h"

namespace rty::vrchat {

/// A line's end in max - 1 units after "…", starting after a space when one is near, never inside a surrogate pair.
/// @param line UTF-16, longer than max.
/// @param max The limit in UTF-16 units.
/// @return The end of the line after "…".
static std::wstring tail(const std::wstring& line, size_t max) {
    size_t start = line.size() - (max - 1);
    if (line[start] >= 0xDC00 && line[start] <= 0xDFFF) ++start;
    size_t space = line.find(L' ', start);
    if (space != std::wstring::npos && space - start < (max - 1) / 2) start = space + 1;
    return L"\u2026" + line.substr(start);
}

std::string fit(const std::string& text, size_t max) {
    std::vector<std::wstring> lines;
    std::wstring all = widen(text);
    for (size_t start = 0, nl; start <= all.size(); start = nl + 1) {
        nl = all.find(L'\n', start);
        if (nl == std::wstring::npos) nl = all.size();
        lines.push_back(all.substr(start, nl - start));
    }
    std::wstring out = lines.back().size() <= max ? lines.back() : tail(lines.back(), max);
    for (size_t i = lines.size() - 1; i-- > 0 && lines[i].size() + 1 + out.size() <= max;) out = lines[i] + L"\n" + out;
    return narrow(out);
}

/// Appends an OSC string: NUL-ended, padded to 4 bytes.
/// @param packet The packet so far.
/// @param s The string.
static void put(std::string& packet, const std::string& s) {
    packet += s;
    packet.append(4 - s.size() % 4, '\0');
}

std::string chatbox_packet(const std::string& text, bool send_now, bool sound) {
    std::string packet;
    put(packet, "/chatbox/input");
    put(packet, std::string(",s") + (send_now ? 'T' : 'F') + (sound ? 'T' : 'F'));
    put(packet, text);
    return packet;
}

void Chatbox::on_result(const models::Result& r, int sentences, int64_t now) {
    if (r.flags & models::RESULT_LATE) return;  // said before Stop: nothing new is sent after it (#175)
    text_.set_keep(sentences);
    text_.apply(r);
    last_change_ = now;
    fresh_ |= ended_;
    ended_ = !(r.flags & models::RESULT_PARTIAL) || r.text.empty();  // empty: the clip came to nothing
}

std::string Chatbox::poll(int64_t now, int linger_ms, int interval_ms) {
    if (linger_ms > 0 && !text_.empty() && now - last_change_ >= linger_ms) {  // as OnScreenOutput::tick
        text_.drop_oldest();
        last_change_ = now;
    }
    std::string text = fit(text_.text());
    if (text.empty() || text == sent_) {  // nothing new: the box stays as it is, then goes
        if (!sent_.empty() && now - last_sent_ >= GONE_MS) {
            sent_.clear();
            models::Result clear;
            clear.flags = models::RESULT_CLEAR;
            text_.apply(clear);  // start over with no words
        }
        return "";
    }
    if (!sent_.empty() && now - last_sent_ < interval_ms) return "";
    first_ = std::exchange(fresh_, false);
    sent_ = text;
    last_sent_ = now;
    return text;
}

}  // namespace rty::vrchat
