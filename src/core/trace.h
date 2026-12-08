#pragma once
// Debug marks on the audio's timeline: values (a series to plot) and events (labelled moments, like the detector's
// threshold crossings), shown by tools/viewer. Off unless a Recorder is in scope on the calling thread: then each
// mark is a lock and a push, else nothing. Plugins mark through Host::trace_value / trace_event, which land here.
#include <cmath>
#include <mutex>
#include <string>
#include <vector>

namespace rty::trace {

struct Mark {
    std::string track;     // e.g. "cfar", "whisper-engine/segments"
    double ms;             // in the stream
    double value = NAN;    // a value's; NAN for an event
    std::string text;      // an event's label
};

class Recorder {
public:
    void add(Mark mark);
    std::vector<Mark> take();  // the marks so far, in the order they came

private:
    std::mutex mutex_;
    std::vector<Mark> marks_;
};

// While alive, marks made on this thread go to `recorder`, their times offset by offset_ms (the stream position of
// the audio being worked on, e.g. a clip's start). Nests; restores the previous scope.
class Scope {
public:
    Scope(Recorder* recorder, double offset_ms);
    ~Scope();
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;

private:
    Recorder* old_recorder_;
    double old_offset_;
};

bool active();  // a Recorder is in scope on this thread: worth building marks
void value(const std::string& track, double ms, double value);
void event(const std::string& track, double ms, const std::string& text);

}  // namespace rty::trace
