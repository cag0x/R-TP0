#include "rty/app/pill.h"

namespace rty::app {

bool Pill::show(const PillMessage& m, int64_t now_ms, int ms) {
    if (m.kind == PillKind::Progress) {
        lasting_ = m;
        return true;
    }
    bool warning_young =
        short_ && now_ms < ends_ && short_->kind == PillKind::Warning && now_ms - shown_ < WARNING_HOLD_MS;
    if (m.kind == PillKind::Info && warning_young) return false;
    if (!ms) ms = m.kind == PillKind::Prompt ? PROMPT_MS : m.kind == PillKind::Warning ? WARNING_MS : INFO_MS;
    short_ = m;
    shown_ = now_ms;
    ends_ = now_ms + ms;
    return true;
}

std::optional<PillMessage> Pill::current(int64_t now_ms) const {
    if (short_ && now_ms < ends_) return short_;
    return lasting_;
}

int64_t Pill::next_change(int64_t now_ms) const { return short_ && now_ms < ends_ ? ends_ - now_ms : -1; }

}  // namespace rty::app
