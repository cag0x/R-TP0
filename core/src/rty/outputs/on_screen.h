#pragma once
/// @file
/// The subtitle as an output: which sentences it shows, and when old ones go.
#include <cstdint>
#include <functional>
#include <string>
#include "rty/core/render.h"
#include "rty/outputs/output.h"
#include "rty/outputs/subtitle_text.h"

namespace rty::outputs {

/// @addtogroup host
/// @{

constexpr int LINGER_SHORTEST_MS = 2000;  ///< with a fixed time: the least a sentence stays while someone talks
/// What plugins get for a reading speed (plugins::Subtitle): a fixed time, until the plugin ABI has reading speed.
constexpr int LINGER_FOR_PLUGINS_MS = 3000;
/// What plugins get for SENTENCES_FIT.
constexpr int SENTENCES_FOR_PLUGINS = 3;

/// The built-in output: the subtitle window. Call tick() regularly (UI thread) for the linger time-out.
class OnScreenOutput : public Output {
public:
    using Clock = std::function<int64_t()>;  ///< milliseconds; steady
    /// The output, given what it needs from the app's subtitle window.
    /// @param show Shows a text (UTF-8) in the subtitle; only its first settled bytes can't change any more, and the
    /// rest is drawn as far toward render::provisional_color()'s faintest as fade says, 0 to 1.
    /// @param set_visible Shows or hides the subtitle.
    /// @param style The subtitle style, read for its linger time and sentence count.
    /// @param now The clock; nullptr for the steady clock (tests pass their own).
    OnScreenOutput(std::function<void(const std::string& text, size_t settled, double fade)> show,
                   std::function<void(bool)> set_visible, const render::Style& style, Clock now = nullptr);
    bool start() override;
    void on_result(const models::Result& r) override;
    void stop() override;
    /// The linger time-out. With a fixed time the oldest sentence goes once the text has been unchanged that long. With
    /// a reading speed (issue #278) the oldest sentence's time (SubtitleText::oldest_reading_ms()) runs down while it
    /// has ended, or nobody talks; it goes at 0, and then the next one's time runs.
    void tick();

private:
    /// Shows the text as it is now.
    void show();
    SubtitleText text_;                                             ///< what the subtitle shows
    std::function<void(const std::string&, size_t, double)> show_;  ///< shows a text
    std::function<void(bool)> set_visible_;                         ///< shows or hides the subtitle
    const render::Style& style_;                                    ///< the subtitle style
    Clock now_;                                                     ///< the clock
    int64_t last_change_ = 0;                                       ///< when the text last changed, by now_
    int64_t last_tick_ = -1;                                        ///< the last tick(), by now_; -1: none yet
    uint64_t reading_id_ = 0;                                       ///< the sentence whose reading time runs
    int64_t read_ms_ = 0;                                           ///< how much of it has run
};

/// @}

}  // namespace rty::outputs
