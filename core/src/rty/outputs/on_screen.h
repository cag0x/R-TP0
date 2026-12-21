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

constexpr int LINGER_SHORTEST_MS = 2000;  ///< the least a sentence stays by its share, or while someone talks
constexpr int LINGER_LONGEST_MS = 10000;  ///< the most it stays by its share
constexpr int LINGER_UNKNOWN_MS = 3000;   ///< how long it stays if how long it was heard isn't known (IPC `result`)

/// How long the oldest sentence stays without new text.
/// @param style The subtitle style: a fixed time, or a share of the time it was heard (LINGER_BY_SPEECH).
/// @param heard_ms SubtitleText::oldest_heard_ms().
/// @return Milliseconds; 0: it never goes.
int64_t linger_time(const render::Style& style, int64_t heard_ms);

/// The built-in output: the subtitle window. Call tick() regularly (UI thread) for the linger time-out.
class OnScreenOutput : public Output {
public:
    using Clock = std::function<int64_t()>;  ///< milliseconds; steady
    /// The output, given what it needs from the app's subtitle window.
    /// @param show Shows a text (UTF-8) in the subtitle; only its first settled bytes can't change any more.
    /// @param set_visible Shows or hides the subtitle.
    /// @param style The subtitle style, read for its linger time and sentence count.
    /// @param now The clock; nullptr for the steady clock (tests pass their own).
    OnScreenOutput(std::function<void(const std::string& text, size_t settled)> show,
                   std::function<void(bool)> set_visible, const render::Style& style, Clock now = nullptr);
    bool start() override;
    void on_result(const models::Result& r) override;
    void stop() override;
    /// The linger time-out: the oldest sentence goes once the text has been unchanged for linger_time().
    void tick();

private:
    /// Shows the text as it is now.
    void show();
    SubtitleText text_;                                     ///< what the subtitle shows
    std::function<void(const std::string&, size_t)> show_;  ///< shows a text
    std::function<void(bool)> set_visible_;                 ///< shows or hides the subtitle
    const render::Style& style_;                            ///< the subtitle style
    Clock now_;                                             ///< the clock
    int64_t last_change_ = 0;                               ///< when the text last changed, by now_
};

/// @}

}  // namespace rty::outputs
