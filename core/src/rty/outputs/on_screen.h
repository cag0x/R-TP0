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
