#pragma once
/// @file
/// The subtitle's text rules, in rty_core so output plugins can show what the subtitle shows
/// (plugins::Host::subtitle()).
#include <cstdint>
#include <string>
#include <vector>
#include "rty/models/engine.h"

namespace rty::outputs {

/// @addtogroup core_text
/// @{

/// What the subtitle shows: the newest whole sentences, each starting a line, then the line still being heard. Text is
/// only ever removed a whole sentence at a time. A sentence ends at . ! ? or …; text after the last end stays open, and
/// the next final result continues it.
class SubtitleText {
public:
    /// Empty text.
    /// @param keep How many whole sentences to show at most.
    explicit SubtitleText(int keep = 2) : keep_(keep) {}
    /// Changes how many whole sentences to show; applied at the next result.
    /// @param keep The number.
    void set_keep(int keep) { keep_ = keep; }
    /// Adds a result: a partial replaces the line being heard, a final adds or continues sentences, a clear empties.
    /// @param r The result.
    /// @return True if the text changed, or how much of it is settled.
    bool apply(const models::Result& r);
    /// Removes the oldest sentence (the linger time-out).
    /// @return True if anything went.
    bool drop_oldest();
    /// Whether there's nothing to show.
    /// @return True if there are no sentences and no partial line.
    bool empty() const { return sentences_.empty() && partial_.empty(); }
    /// Whether the last line can still change.
    /// @return True if there is provisional text.
    bool provisional() const { return !partial_.empty(); }
    /// How much audio the oldest sentence came from (the partial line's, if that's all there is): the new audio of
    /// every result with a part of it, so an overlap counts once and a sentence over several clips adds them up.
    /// @return Milliseconds; -1 if its results had no times (end_ms not after start_ms).
    int64_t oldest_heard_ms() const { return sentences_.empty() ? partial_heard_ms_ : sentences_.front().heard_ms; }
    /// The text to show.
    /// @param settled Gets how many of its bytes, from the start, can't change any more; the rest is provisional.
    /// @return UTF-8; '\n' starts a paragraph.
    std::string text(size_t* settled = nullptr) const;

private:
    /// A sentence, whole or still open.
    struct Sentence {
        std::string text;  ///< UTF-8
        bool open;         ///< no end punctuation yet: the next final text continues it
        bool paragraph;    ///< starts a new paragraph
        int64_t heard_ms;  ///< see oldest_heard_ms()
    };
    /// The audio a result adds to what was heard before it.
    /// @param r The result.
    /// @return Milliseconds, or -1 if it has no times.
    int64_t new_audio(const models::Result& r);
    std::vector<Sentence> sentences_;  ///< oldest first
    std::string partial_;              ///< the line still being heard
    int64_t partial_heard_ms_ = -1;    ///< its audio, as Sentence::heard_ms
    int64_t last_start_ms_ = 0;        ///< the last final result's start_ms
    int64_t heard_until_ms_ = 0;       ///< where the audio of the final results so far ends
    bool paragraph_pending_ = false;   ///< the next sentence starts a paragraph
    int keep_;                         ///< how many whole sentences to show at most
};

/// @}

}  // namespace rty::outputs
