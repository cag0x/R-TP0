#pragma once
/// @file
/// Debug marks on the audio's timeline: values (a series to plot) and events (labelled moments, like the detector's
/// threshold crossings), shown by tools/viewer. Off unless a Recorder is in scope on the calling thread: then each
/// mark is a lock and a push, else nothing. Plugins mark through Host::trace_value / trace_event, which land here.
#include <cmath>
#include <mutex>
#include <string>
#include <vector>

namespace rty::trace {

/// @addtogroup core_system
/// @{

/// One mark on the timeline: a value or an event.
struct Mark {
    std::string track;   ///< e.g. "cfar", "whisper-engine/segments"
    double ms;           ///< in the stream
    double value = NAN;  ///< a value's; NAN for an event
    std::string text;    ///< an event's label
};

/// Collects the marks made while it's in scope (see Scope), from any thread.
class Recorder {
public:
    /// Keeps a mark.
    /// @param mark The mark, its time already in the stream.
    void add(Mark mark);
    /// Takes the marks so far.
    /// @return The marks, in the order they came; the recorder is empty after.
    std::vector<Mark> take();

private:
    std::mutex mutex_;         ///< guards marks_
    std::vector<Mark> marks_;  ///< the marks so far
};

/// While alive, marks made on this thread go to `recorder`, their times offset by offset_ms (the stream position of
/// the audio being worked on, e.g. a clip's start). Nests; restores the previous scope.
class Scope {
public:
    /// Sends this thread's marks to recorder.
    /// @param recorder Where the marks go; nullptr: nowhere.
    /// @param offset_ms Added to the marks' times: the stream position of the audio being worked on.
    Scope(Recorder* recorder, double offset_ms);
    /// Restores the scope that was in place before.
    ~Scope();
    Scope(const Scope&) = delete;             ///< scopes don't copy
    Scope& operator=(const Scope&) = delete;  ///< scopes don't copy

private:
    Recorder* old_recorder_;  ///< the scope before's recorder
    double old_offset_;       ///< the scope before's offset
};

/// Whether marks made on this thread are kept.
/// @return True if a Recorder is in scope on this thread: worth building marks.
bool active();
/// Marks a value.
/// @param track The series, e.g. "cfar".
/// @param ms When, from the start of the audio being worked on.
/// @param value The value.
void value(const std::string& track, double ms, double value);
/// Marks an event.
/// @param track The track, e.g. "cfar".
/// @param ms When, from the start of the audio being worked on.
/// @param text Its label.
void event(const std::string& track, double ms, const std::string& text);

/// @}

}  // namespace rty::trace
