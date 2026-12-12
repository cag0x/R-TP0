#pragma once
/// @file
/// The subtitle's text rules, in rty_core so output plugins can show what the subtitle shows
/// (plugins::Host::subtitle()).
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
    /// @return True if the text changed.
    bool apply(const models::Result& r);
    /// Removes the oldest sentence (the linger time-out).
    /// @return True if anything went.
    bool drop_oldest();
    /// Whether there's nothing to show.
    /// @return True if there are no sentences and no partial line.
    bool empty() const { return sentences_.empty() && partial_.empty(); }
    /// The text to show.
    /// @return UTF-8; '\n' starts a paragraph.
    std::string text() const;

private:
    /// A sentence, whole or still open.
    struct Sentence {
        std::string text;  ///< UTF-8
        bool open;         ///< no end punctuation yet: the next final text continues it
        bool paragraph;    ///< starts a new paragraph
    };
    std::vector<Sentence> sentences_;  ///< oldest first
    std::string partial_;              ///< the line still being heard
    bool paragraph_pending_ = false;   ///< the next sentence starts a paragraph
    int keep_;                         ///< how many whole sentences to show at most
};

/// @}

}  // namespace rty::outputs
