/// @file
/// Implementation of rty/outputs/on_screen.h.
/// @ingroup host
#include "rty/outputs/on_screen.h"
#include <algorithm>
#include <chrono>
#include <utility>

namespace rty::outputs {

using namespace models;

int64_t linger_time(const render::Style& style, int64_t heard_ms) {
    if (style.linger_ms != render::LINGER_BY_SPEECH) return style.linger_ms;
    if (heard_ms < 0) return LINGER_UNKNOWN_MS;
    return std::clamp<int64_t>(heard_ms * style.linger_percent / 100, LINGER_SHORTEST_MS, LINGER_LONGEST_MS);
}

OnScreenOutput::OnScreenOutput(std::function<void(const std::string&, size_t)> show,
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
    text_.set_keep(style_.sentences);
    if (text_.apply(r)) show();
    last_change_ = now_();
}

void OnScreenOutput::tick() {
    int64_t linger = linger_time(style_, text_.oldest_heard_ms());
    if (linger > 0 && text_.provisional())  // someone talks: the next update comes, so nothing goes just before it
        linger = std::max<int64_t>(linger, LINGER_SHORTEST_MS);
    if (linger <= 0 || text_.empty() || now_() - last_change_ < linger) return;
    if (text_.drop_oldest()) show();
    last_change_ = now_();  // the next sentence gets its own linger time
}

void OnScreenOutput::show() {
    size_t settled = 0;
    std::string text = text_.text(&settled);
    show_(text, settled);
}

void OnScreenOutput::stop() { set_visible_(false); }

}  // namespace rty::outputs
