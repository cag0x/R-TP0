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

constexpr int READING_SHORTEST_MS = 1500;  ///< the least a sentence stays by reading speed (issue #278)
constexpr int READING_LONGEST_MS = 20000;  ///< the most

/// How much longer an unsure word stays (issue #278): from 1 (sure) to 3 (not sure at all), along a logistic curve
/// scaled to end there, so it turns at middle; a straight line at steepness 0.
/// @param certainty 0 to 1; outside, brought within.
/// @param middle Where the curve turns, 0 to 1.
/// @param steepness How suddenly; 0: a straight line.
/// @return 1 to 3.
double unsure_stretch(double certainty, double middle, double steepness);

/// How many words a text has, for reading speed: Chinese and Japanese letters count as half a word each, as they have
/// no spaces.
/// shortcut: Thai and other scripts without spaces count as one word per piece; count them when someone reads them.
/// @param text UTF-8.
/// @return Words.
double count_words(const std::string& text);

/// What the subtitle shows: the newest whole sentences, each starting a line, then the line still being heard. Text is
/// only ever removed a whole sentence at a time. A sentence ends at . ! ? or …; text after the last end stays open, and
/// the next final result continues it.
class SubtitleText {
public:
    /// Empty text.
    /// @param keep How many whole sentences to show at most; 0: no limit.
    explicit SubtitleText(int keep = 2) : keep_(keep) {}
    /// Changes how many whole sentences to show; applied at the next result.
    /// @param keep The number; 0: no limit.
    void set_keep(int keep) { keep_ = keep; }
    /// Adds a result: a partial replaces the line being heard, a final adds or continues sentences, a clear empties.
    /// @param r The result.
    /// @return True if the text changed, how much of it is settled, or the provisional line's certainty.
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
    /// @return The certainty of the provisional line's result, 0 to 1 (Result::confidence; unknown counts as sure).
    double provisional_certainty() const { return partial_certainty_; }
    /// Which sentence is the oldest: its number changes when it goes.
    /// @return A number, 0 if there's no whole or open sentence (a partial line alone has none).
    uint64_t oldest_id() const { return sentences_.empty() ? 0 : sentences_.front().id; }
    /// Whether the oldest sentence has ended: no final text continues it.
    /// @return False if it is open, or there is none.
    bool oldest_ended() const { return !sentences_.empty() && !sentences_.front().open; }
    /// How long the oldest sentence stays by reading speed (issue #278): each of its words 60000 / wpm ms, times
    /// unsure_stretch() of the certainty of the result it came in (Result::confidence; unknown counts as sure), within
    /// READING_SHORTEST_MS and READING_LONGEST_MS.
    /// @param wpm Words a minute.
    /// @param middle unsure_stretch()'s, 0 to 1.
    /// @param steepness unsure_stretch()'s.
    /// @return Milliseconds; 0 if there's no sentence.
    int64_t oldest_reading_ms(int wpm, double middle, double steepness) const;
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
        uint64_t id;       ///< see oldest_id()
        /// Its pieces from each result: how many words, and how sure the engine was of them (0 to 1).
        std::vector<std::pair<double, double>> parts;
    };
    std::vector<Sentence> sentences_;  ///< oldest first
    std::string partial_;              ///< the line still being heard
    double partial_certainty_ = 1;     ///< provisional_certainty()
    bool paragraph_pending_ = false;   ///< the next sentence starts a paragraph
    int keep_;                         ///< how many whole sentences to show at most; 0: no limit
    uint64_t next_id_ = 1;             ///< the next sentence's id
};

/// @}

}  // namespace rty::outputs
