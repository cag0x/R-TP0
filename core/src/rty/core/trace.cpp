/// @file
/// Implementation of rty/core/trace.h.
/// @ingroup core_system
#include "rty/core/trace.h"
#include <utility>

namespace rty::trace {

namespace {
thread_local Recorder* t_recorder = nullptr;  ///< this thread's Scope's recorder
thread_local double t_offset = 0;             ///< this thread's Scope's offset
}  // namespace

void Recorder::add(Mark mark) {
    std::lock_guard<std::mutex> lock(mutex_);
    marks_.push_back(std::move(mark));
}

std::vector<Mark> Recorder::take() {
    std::lock_guard<std::mutex> lock(mutex_);
    return std::exchange(marks_, {});
}

Scope::Scope(Recorder* recorder, double offset_ms) : old_recorder_(t_recorder), old_offset_(t_offset) {
    t_recorder = recorder;
    t_offset = offset_ms;
}

Scope::~Scope() {
    t_recorder = old_recorder_;
    t_offset = old_offset_;
}

bool active() { return t_recorder != nullptr; }

void value(const std::string& track, double ms, double v) {
    if (t_recorder) t_recorder->add({track, t_offset + ms, v, {}});
}

void event(const std::string& track, double ms, const std::string& text) {
    if (t_recorder) t_recorder->add({track, t_offset + ms, NAN, text});
}

}  // namespace rty::trace
