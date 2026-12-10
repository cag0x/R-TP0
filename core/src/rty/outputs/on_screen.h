#pragma once
/// @file
/// The subtitle as an output: which sentences it shows, and when old ones go.
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
#include "rty/core/render.h"
#include "rty/outputs/output.h"

namespace rty::outputs {

/// @addtogroup host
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

/// The built-in output: the subtitle window. Call tick() regularly (UI thread) for the linger time-out.
class OnScreenOutput : public Output {
public:
    using Clock = std::function<int64_t()>;  ///< milliseconds; steady
    /// The output, given what it needs from the app's subtitle window.
    /// @param show Shows a text (UTF-8) in the subtitle.
    /// @param set_visible Shows or hides the subtitle.
    /// @param style The subtitle style, read for its linger time and sentence count.
    /// @param now The clock; nullptr for the steady clock (tests pass their own).
    OnScreenOutput(std::function<void(const std::string& text)> show, std::function<void(bool)> set_visible,
                   const render::Style& style, Clock now = nullptr);
    bool start() override;
    void on_result(const models::Result& r) override;
    void stop() override;
    /// The linger time-out: the oldest sentence goes once the text has been unchanged for the style's linger time.
    void tick();

private:
    SubtitleText text_;                             ///< what the subtitle shows
    std::function<void(const std::string&)> show_;  ///< shows a text
    std::function<void(bool)> set_visible_;         ///< shows or hides the subtitle
    const render::Style& style_;                    ///< the subtitle style
    Clock now_;                                     ///< the clock
    int64_t last_change_ = 0;                       ///< when the text last changed, by now_
};

/// @}

}  // namespace rty::outputs
