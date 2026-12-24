/// @file
/// Implementation of rty/outputs/on_screen.h.
/// @ingroup host
#include "rty/outputs/on_screen.h"
#include <algorithm>
#include <chrono>
#include <utility>

namespace rty::outputs {

using namespace models;

OnScreenOutput::OnScreenOutput(std::function<void(const std::string&, size_t, double)> show,
                               std::function<void(bool)> set_visible, const render::Style& style, Clock now)
    : text_(style.sentences),
      show_(std::move(show)),
      set_visible_(std::move(set_visible)),
      style_(style),
      now_(now ? std::move(now) : [] {
          return (int64_t)std::chrono::duration_cast<std::chrono::milliseconds>(
                     std::chrono::steady_clock::now().time_since_epoch())
              .count();
      }) {}

bool OnScreenOutput::start() {
    set_visible_(true);
    return true;
}

void OnScreenOutput::on_result(const Result& r) {
    if (r.flags & RESULT_LATE) return;  // said before Stop: for records, nothing new shows after it (#175)
    text_.set_keep(style_.sentences);
    if (text_.apply(r)) show();
    last_change_ = now_();
}

void OnScreenOutput::tick() {
    const int64_t now = now_(), since = last_tick_ < 0 ? 0 : now - last_tick_;
    last_tick_ = now;
    if (style_.linger_ms < render::LINGER_READING) {
        if (text_.oldest_id() != reading_id_) reading_id_ = text_.oldest_id(), read_ms_ = 0;
        if (!reading_id_ || (!text_.oldest_ended() && text_.provisional())) return;  // still being said
        read_ms_ += since;  // steadily, however unevenly results come (user)
        if (read_ms_ <
            text_.oldest_reading_ms(-style_.linger_ms, style_.unsure_middle / 100.0, style_.unsure_steepness))
            return;
        if (text_.drop_oldest()) show();
        return;
    }
    int64_t linger = style_.linger_ms;
    if (linger > 0 && text_.provisional())  // someone talks: the next update comes, so nothing goes just before it
        linger = std::max<int64_t>(linger, LINGER_SHORTEST_MS);
    if (linger <= 0 || text_.empty() || now_() - last_change_ < linger) return;
    if (text_.drop_oldest()) show();
    last_change_ = now_();  // the next sentence gets its own linger time
}

void OnScreenOutput::show() {
    size_t settled = 0;
    std::string text = text_.text(&settled);
    // Issue #296: as far toward the faintest as the curve of #278 stretches its time, 0 (sure) to 1 (not at all)
    const double fade =
        (unsure_stretch(text_.provisional_certainty(), style_.unsure_middle / 100.0, style_.unsure_steepness) - 1) / 2;
    show_(text, settled, fade);
}

void OnScreenOutput::stop() { set_visible_(false); }

}  // namespace rty::outputs
