#pragma once
/// @file
/// What the VRChat chatbox shows and when it's sent: no sockets, no threads and no clock of its own, so
/// plugins/vrchat-osc/tests can test it.
/// @ingroup plugin_vrchat_osc
#include <cstdint>
#include <string>
#include "rty/models/engine.h"
#include "rty/outputs/subtitle_text.h"

namespace rty::vrchat {

constexpr size_t MAX_CHARS = 144;  ///< VRChat's chatbox limit, in UTF-16 units (VRChat is C#)
/// With no new message the box is taken as gone after this, and the chatbox starts over with no words (user decision
/// 2026-12-10: our own timer, not VRChat's).
constexpr int64_t GONE_MS = 5000;

/// Fits text in the chatbox: the newest whole lines (sentences) that fit. A newest line too long on its own keeps its
/// end, cut at a word where it can be, after "…".
/// @param text UTF-8, lines split by '\n'.
/// @param max The limit in UTF-16 units.
/// @return UTF-8, at most max UTF-16 units.
std::string fit(const std::string& text, size_t max = MAX_CHARS);

/// The OSC message VRChat's chatbox reads: `/chatbox/input`, the text and two flags.
/// @param text UTF-8.
/// @param send_now Show it at once; false puts it in the chatbox keyboard instead.
/// @param sound Play VRChat's notification sound.
/// @return The UDP payload.
std::string chatbox_packet(const std::string& text, bool send_now, bool sound);

/// Mirrors the subtitle (outputs::SubtitleText, and the linger rule of outputs::OnScreenOutput::tick()) and decides
/// what to send: only a change, never an empty box, never faster than the interval (only the newest text waits).
class Chatbox {
public:
    /// Takes a result.
    /// @param r The result.
    /// @param sentences The subtitle's sentence count (plugins::Subtitle).
    /// @param now Milliseconds, steady.
    void on_result(const models::Result& r, int sentences, int64_t now);
    /// Call often: runs the linger time-out and says what to send.
    /// @param now Milliseconds, steady.
    /// @param linger_ms The subtitle's linger time; 0: never.
    /// @param interval_ms The least time between messages.
    /// @return The text to send now, or "" for nothing.
    std::string poll(int64_t now, int linger_ms, int interval_ms);
    /// Whether the message poll() last returned is the first of its clip: only that one plays the sound, not each
    /// update of a clip's provisional text.
    /// @return True if it is.
    bool first() const { return first_; }

private:
    outputs::SubtitleText text_;  ///< what the subtitle would show
    int64_t last_change_ = 0;     ///< when text_ last changed, for the linger time-out
    int64_t last_sent_ = 0;       ///< when the last message went
    bool ended_ = true;           ///< the last result was settled: the next one is a new clip's
    bool fresh_ = false;          ///< a new clip's text came, and no message since
    bool first_ = false;          ///< see first()
    std::string sent_;            ///< what the box shows; "" once it's gone
};

}  // namespace rty::vrchat
