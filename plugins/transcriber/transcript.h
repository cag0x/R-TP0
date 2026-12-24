#pragma once
/// @file
/// What the transcriber writes: the recording's cues, timed from the toggle, and each file format made from them.
/// No files, threads or clock of its own, so plugins/transcriber/tests can test it.
/// @ingroup plugin_transcriber
#include <cstdint>
#include <string>
#include <vector>
#include "rty/models/engine.h"

namespace rty::transcriber {

/// One settled piece of the transcript.
struct Cue {
    int64_t start_ms = 0;   ///< from the start of the recording
    int64_t end_ms = 0;     ///< from the start of the recording
    std::string text;       ///< UTF-8, one line
    std::string language;   ///< the detected source language ("ja"), empty if unknown
    float confidence = -1;  ///< 0..1, -1 if unknown
};

/// Collects a recording's final results as cues timed from the recording's start (the toggle), not from the audio
/// stream. The first cue, and the first after the stream starts over (listening restarted: RESULT_RESTART came, or a
/// clip starts before or ends no later than the last one did), is placed by the clock: it ends when it arrives, and
/// starts at 0 if it began before the recording. The cues after it keep the stream's own spacing.
class Transcript {
public:
    /// Starts a recording with no cues.
    /// @param now_ms The clock when recording was switched on.
    void start(int64_t now_ms);
    /// Adds a final result with text as a cue; RESULT_RESTART starts the stream over; anything else is ignored.
    /// @param r The result.
    /// @param now_ms The clock now.
    /// @return True if a cue was added.
    bool on_result(const models::Result& r, int64_t now_ms);
    /// Takes what was said after a moment off the last cue, sentence by sentence (split_sentences()); a sentence going
    /// on at that moment stays. A cue wholly after it goes.
    /// @param now_ms The moment, on the clock.
    /// @return The text taken off, "" if none.
    std::string cut(int64_t now_ms);
    /// The cues so far.
    /// @return Oldest first.
    const std::vector<Cue>& cues() const { return cues_; }

private:
    int64_t start_ = 0;            ///< the clock at start()
    int64_t offset_ = 0;           ///< added to a result's stream times to get recording times
    int64_t last_stream_ms_ = -1;  ///< the last result's stream start; -1: none since start()
    int64_t last_end_ms_ = -1;     ///< the last result's stream end; -1: none since start()
    std::vector<Cue> cues_;        ///< the cues
};

/// The cues as short lines for subtitles: each sentence is a cue of its own, and one too long to read in two lines is
/// cut between words. A cue's time is shared among its lines by their length, so the times inside it are estimates;
/// they never overlap and never leave the cue. A line too short to be read stays with its neighbor.
/// @param cues The cues.
/// @return The lines, with the language and confidence of their cue. The cues as they are if Windows has no ICU
///         (before Windows 10 1903).
std::vector<Cue> split_sentences(const std::vector<Cue>& cues);
/// A time as SubRip and WebVTT write it.
/// @param ms Milliseconds, 0 or more.
/// @param decimal ',' for SubRip, '.' for WebVTT.
/// @return `HH:MM:SS,mmm`.
std::string timestamp(int64_t ms, char decimal);
/// The cues as a SubRip (.srt) file.
/// @param cues The cues.
/// @return The file's text.
std::string srt(const std::vector<Cue>& cues);
/// The cues as a WebVTT (.vtt) file.
/// @param cues The cues.
/// @return The file's text.
std::string vtt(const std::vector<Cue>& cues);
/// The cues as plain text, one line each.
/// @param cues The cues.
/// @return The file's text.
std::string text(const std::vector<Cue>& cues);
/// The cues as JSON lines (.jsonl), one object per cue: start_ms, end_ms, text, and language and confidence when known.
/// @param cues The cues.
/// @return The file's text.
std::string jsonl(const std::vector<Cue>& cues);
/// The cues as an Advanced SubStation Alpha (.ass) file, with one plain style.
/// @param cues The cues.
/// @return The file's text.
std::string ass(const std::vector<Cue>& cues);
/// The cues as a reStructuredText (.rst) document: a title, then each cue as a paragraph after its time.
/// @param cues The cues.
/// @param title The document's title.
/// @return The file's text.
std::string rst(const std::vector<Cue>& cues, const std::string& title);
/// The cues as a Word document (.docx): a title, then each cue as a paragraph after its time.
/// @param cues The cues.
/// @param title The document's title.
/// @return The file's bytes (a zip), or empty if zipping failed.
std::string docx(const std::vector<Cue>& cues, const std::string& title);
/// The cues through a text template (inja, Jinja-style). The template sees `title`, and `cues`: each with `start`
/// and `end` (`HH:MM:SS,mmm`), `start_ms`, `end_ms`, `text`, `language` and `confidence` (-1 if unknown).
/// @param cues The cues.
/// @param title The document's title.
/// @param tmpl The template's text.
/// @param error Set to what's wrong when the template can't be rendered.
/// @return The rendered text, or empty with error set.
std::string render_template(const std::vector<Cue>& cues, const std::string& title, const std::string& tmpl,
                            std::string& error);
/// The extensions of the files a recording gets from its settings, besides a template's.
inline constexpr const char* FILE_EXTENSIONS[] = {".srt", ".vtt", ".txt", ".jsonl", ".ass", ".rst", ".docx"};
/// The extension a template's output gets: the template's own, after `.inja`, `.jinja` or `.j2` is taken off
/// (`notes.md.inja` -> `.md`, `page.html` -> `.html`). One of FILE_EXTENSIONS gets `.template` before it
/// (`plain.j2` -> `.template.txt`), so the output never takes the place of a file the settings ask for.
/// @param path The template's file name or path.
/// @return The extension with its dot; `.template.txt` if it has none.
std::string template_extension(const std::string& path);

}  // namespace rty::transcriber
