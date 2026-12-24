/// @file
/// The transcriber output: while recording, writes the transcript to files (transcript.h makes them). This file holds
/// the settings page, the Recording toggle and its global shortcut, and the thread that writes the files.
/// @ingroup plugin_transcriber
#include <windows.h>
#include <shlobj.h>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <set>
#include <thread>
#include "rty/core/hotkey.h"
#include "rty/core/utf8.h"
#include "rty/plugins/plugin_api.h"
#include "transcript.h"

namespace {

/// How long after a stop its last clip's text is still taken: a clip lasts up to 25 s, then the engine works on it.
constexpr int64_t LATE_MS = 60000;
/// How long after a failed write the recording's files are written again, when nothing else changes first (#282).
constexpr auto RETRY = std::chrono::seconds(2);

using rty::narrow;
using rty::widen;
using rty::plugins::Field;

/// The steady clock.
/// @return Milliseconds.
int64_t now_ms() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

/// Where transcripts go unless the user picks another folder: `Documents\R-TP0 transcripts`.
/// @return The folder, UTF-8.
std::string default_folder() {
    PWSTR docs = nullptr;
    std::wstring dir = SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &docs)) ? docs : L".";
    CoTaskMemFree(docs);
    return narrow(dir + L"\\R-TP0 transcripts");
}

/// A recording's file name, from the local time it started: `2026-12-10 18-30-05`.
/// @return The name without extension.
std::string stamp() {
    std::time_t t = std::time(nullptr);
    std::tm local{};
    localtime_s(&local, &t);
    char out[32];
    std::strftime(out, sizeof out, "%Y-%m-%d %H-%M-%S", &local);
    return out;
}

/// The output: settings page, recording, shortcut and writing threads.
class Transcriber : public rty::outputs::Output {
public:
    /// Registers the settings page. Recording always starts off: a restart doesn't resume one.
    /// @param host What the app offers the plugin.
    explicit Transcriber(rty::plugins::Host& host) : host_(host), log_("Transcriber", host.log()) {
        host.set_setting("recording", "false");
        rty::plugins::SettingsPage page;
        page.title = "Save to a file";
        // key, label, type, default, min, max, choices, advanced, description, group
        Field template_file{"template",
                            "Your own template",
                            Field::Type::File,
                            "",
                            0,
                            0,
                            {},
                            true,
                            "A Jinja text file that sets the layout of the file",
                            "More file types"};
        template_file.filter = "Jinja template|*.jinja;*.j2;*.txt";
        page.fields = {
            {"recording",
             "Saving",
             Field::Type::Bool,
             "false",
             0,
             0,
             {},
             false,
             "While on, everything said goes to a new file"},
            {"shortcut",
             "Start or stop saving",
             Field::Type::Hotkey,
             "Ctrl+Alt+R",
             0,
             0,
             {},
             false,
             "Works everywhere, also inside games"},
            {"folder", "Folder", Field::Type::Folder, default_folder(), 0, 0, {}, false, "Where the files go", "Where"},
            {"txt", "Plain text (.txt)", Field::Type::Bool, "true", 0, 0, {}, false, "To read or copy", "File types"},
            {"srt",
             "Subtitles for a video (.srt)",
             Field::Type::Bool,
             "true",
             0,
             0,
             {},
             false,
             "Most video players and editors open these",
             "File types"},
            {"docx",
             "Word document (.docx)",
             Field::Type::Bool,
             "false",
             0,
             0,
             {},
             false,
             "Opens in Word and most other word processors",
             "File types"},
            {"vtt",
             "Web subtitles (.vtt)",
             Field::Type::Bool,
             "false",
             0,
             0,
             {},
             true,
             "For videos on web pages",
             "More file types"},
            {"ass",
             "Styled subtitles (.ass)",
             Field::Type::Bool,
             "false",
             0,
             0,
             {},
             true,
             "Subtitles that keep their font and colors",
             "More file types"},
            {"jsonl",
             "JSON lines (.jsonl)",
             Field::Type::Bool,
             "false",
             0,
             0,
             {},
             true,
             "One line of data per sentence, for programs",
             "More file types"},
            {"rst",
             "reStructuredText (.rst)",
             Field::Type::Bool,
             "false",
             0,
             0,
             {},
             true,
             "Plain text with markup, for documentation",
             "More file types"},
            template_file,
        };
        page.on_change = [this](const std::string& key, const std::string& value) { on_change(key, value); };
        host.register_settings_page(page);
    }
    /// Stops the threads if they still run.
    ~Transcriber() override { stop(); }

    /// Starts the threads; a recording switched on while the output was off begins now.
    /// @return True.
    bool start() override {
        std::lock_guard<std::mutex> lock(mutex_);
        stopping_ = false;
        running_ = true;
        if (recording_) begin();
        writer_ = std::thread([this] { write_loop(); });
        keys_ = std::thread([this] { key_loop(); });
        return true;
    }

    /// Adds a final result to the recording and wakes the writer; never touches a file.
    /// @param r The result.
    void on_result(const rty::models::Result& r) override {
        std::lock_guard<std::mutex> lock(mutex_);
        rty::models::Result rest = r;
        if (stopped_ms_ >= 0) add_late(rest);
        if (recording_ && now_.transcript.on_result(rest, now_ms())) {
            now_.dirty = true;
            wake_.notify_one();
        }
    }

    /// Writes what's left and stops the threads.
    void stop() override {
        if (!writer_.joinable()) return;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stopping_ = true;
            running_ = false;
        }
        wake_.notify_one();
        writer_.join();
        while (!PostThreadMessageW(keys_id_, WM_QUIT, 0, 0)) Sleep(1);  // its queue may not be made yet
        keys_.join();
        keys_id_ = 0;  // else a quick start and stop would post WM_QUIT to this ended thread's id, maybe reused (#236)
    }

private:
    /// A field changed (UI thread).
    /// @param key The field.
    /// @param value Its value, valid for the field.
    void on_change(const std::string& key, const std::string& value) {
        std::lock_guard<std::mutex> lock(mutex_);
        bool on = value == "true";
        if (key == "recording" && on != recording_) {
            recording_ = on;
            if (running_ && on) {
                begin();
                now_.dirty = true;  // the files are there from the start
            } else if (running_) {
                // Written once more now. Someone may be talking: that clip's text comes later, and is added then (#16).
                // shortcut: one stopped recording; stopped again before that text came, the newer one gets it. Takes
                // two toggles within one clip; keep a list of stopped recordings if that ever matters.
                before_ = now_;
                before_.folder = folder_;
                before_.dirty = true;
                now_.dirty = false;
                stopped_ms_ = now_ms();
            }
            wake_.notify_one();
        }
        if (key == "shortcut") {
            shortcut_ = value;
            if (keys_id_) PostThreadMessageW(keys_id_, WM_APP, 0, 0);
        }
        if (key == "folder") folder_ = value;
        if (key == "srt") srt_ = on;
        if (key == "vtt") vtt_ = on;
        if (key == "txt") txt_ = on;
        if (key == "jsonl") jsonl_ = on;
        if (key == "ass") ass_ = on;
        if (key == "rst") rst_ = on;
        if (key == "docx") docx_ = on;
        if (key == "template") template_ = value;
    }

    /// Starts a new recording: new files, no cues. Called with mutex_ held.
    void begin() {
        now_.transcript.start(now_ms());
        now_.name = free_name(stamp());
        LOG_INFO(log_, "recording to %s", (folder_ + "\\" + now_.name).c_str());
    }

    /// A name for a recording's files that no other recording has (#237): the stamp, else with " (2)", " (3)"... A
    /// quick off and on, or the clock put back an hour, would otherwise write over a transcript. Called with mutex_
    /// held.
    /// @param stamp The recording's start, from stamp().
    /// @return The name.
    std::string free_name(const std::string& stamp) {
        std::error_code ec;
        auto has_files = [&](const std::string& name) {
            std::string base = folder_ + "\\" + name;
            if (!template_.empty() &&
                std::filesystem::exists(widen(base + rty::transcriber::template_extension(template_)), ec))
                return true;
            for (const char* ext : rty::transcriber::FILE_EXTENSIONS)
                if (std::filesystem::exists(widen(base + ext), ec)) return true;
            return false;
        };
        for (int n = 1;; ++n) {
            std::string name = n == 1 ? stamp : stamp + " (" + std::to_string(n) + ")";
            if (used_.count(name) || has_files(name)) continue;  // used_: its files may not be written yet
            used_.insert(name);
            return name;
        }
    }

    /// A final result after a stop: what was said before the stop goes to the stopped recording. Called with mutex_
    /// held.
    /// @param r The result; what is left of it is for the recording going on now, if any.
    void add_late(rty::models::Result& r) {
        if (!(r.flags & rty::models::RESULT_FINAL) || r.end_ms <= r.start_ms) return;  // not heard: IPC `result`
        auto with = before_.transcript;
        const int64_t now = now_ms();
        if (now - stopped_ms_ <= LATE_MS && !with.on_result(r, now)) return;
        const size_t had = before_.transcript.cues().size();
        std::string rest = with.cues().size() > had ? with.cut(stopped_ms_) : "";
        if (with.cues().size() == had) {  // too late, or a clip from after the stop: nothing more comes
            stopped_ms_ = -1;
            return;
        }
        before_.transcript = with;
        before_.dirty = before_.late = true;
        wake_.notify_one();
        r.text = rest;
        r.start_ms = std::max(r.start_ms, r.end_ms - (now - stopped_ms_));
    }

    /// The writing thread: rewrites the recording's files whenever it changed. Whole files, written to a temporary
    /// file and renamed, so a crash never leaves half of one.
    /// shortcut: every file is rewritten per cue (O(cues)); fine for hours of talk, append if it ever isn't.
    void write_loop() {
        std::unique_lock<std::mutex> lock(mutex_);
        // A file of it failed: written again after RETRY, unless it changes first, and once more at the stop (#282).
        // shortcut: one recording at a time; if both fail, the one written last is retried. Keep a list if that
        // matters.
        Recording* retry = nullptr;
        bool tried_at_stop = false;
        while (true) {
            auto ready = [this] { return before_.dirty || now_.dirty || stopping_; };
            if (!retry)
                wake_.wait(lock, ready);
            else if (!wake_.wait_for(lock, RETRY, ready))
                retry->dirty = true;
            if (before_.dirty || now_.dirty) {
                const bool last = before_.dirty;  // a write after a stop
                Recording& recording = last ? before_ : now_;
                recording.dirty = false;
                auto cues = recording.transcript.cues();
                std::string base = (last ? before_.folder : folder_) + "\\" + recording.name;
                bool srt = srt_, vtt = vtt_, txt = txt_, jsonl = jsonl_, ass = ass_, rst = rst_, docx = docx_;
                std::string title = "Transcript " + recording.name;
                std::string tmpl = template_;
                lock.unlock();
                auto lines = rty::transcriber::split_sentences(cues);  // for the files with a time on every line
                bool ok = true;
                if (srt) ok = write(base + ".srt", rty::transcriber::srt(lines)) && ok;
                if (vtt) ok = write(base + ".vtt", rty::transcriber::vtt(lines)) && ok;
                if (txt) ok = write(base + ".txt", rty::transcriber::text(cues)) && ok;
                if (jsonl) ok = write(base + ".jsonl", rty::transcriber::jsonl(lines)) && ok;
                if (ass) ok = write(base + ".ass", rty::transcriber::ass(lines)) && ok;
                if (rst) ok = write(base + ".rst", rty::transcriber::rst(cues, title)) && ok;
                if (docx) ok = write(base + ".docx", rty::transcriber::docx(cues, title)) && ok;
                if (!tmpl.empty()) write_template(tmpl, base, lines, title);
                // tests wait for this line: the files are written
                if (last && !recording.late)
                    LOG_INFO(log_, "recording stopped: %zu cues in %s", cues.size(), base.c_str());
                if (last && recording.late)
                    LOG_INFO(log_, "late text added: %zu cues in %s", cues.size(), base.c_str());
                lock.lock();
                if (!ok)
                    retry = &recording;
                else if (retry == &recording)
                    retry = nullptr;
            }
            if (stopping_ && !before_.dirty && !now_.dirty) {
                if (!retry || tried_at_stop) return;
                tried_at_stop = true;
                retry->dirty = true;  // so the last lines aren't lost
            }
        }
    }

    /// Writes one file whole. Logs only when writing that file starts or stops working.
    /// @param path UTF-8.
    /// @param body The file's bytes.
    /// @return False if it couldn't be written.
    bool write(const std::string& path, const std::string& body) {
        std::filesystem::path file(widen(path)), tmp(widen(path + ".tmp"));
        std::error_code ec;
        std::filesystem::create_directories(file.parent_path(), ec);
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        out.write(body.data(), (std::streamsize)body.size());
        out.close();  // a small file reaches the disk only now: a full disk shows here (#243)
        bool ok = !out.fail();
        if (ok) std::filesystem::rename(tmp, file, ec);
        ok = ok && !ec;
        if (!ok) std::filesystem::remove(tmp, ec);  // nothing half-written stays in the user's folder (#242)
        if (ok == (failing_.count(path) > 0)) {     // each file on its own: one that's locked doesn't flip the rest
            if (ok)
                LOG_INFO(log_, "writing %s again", path.c_str());
            else
                LOG_WARN(log_, "can't write %s", path.c_str());
        }
        if (ok)
            failing_.erase(path);
        else
            failing_.insert(path);
        return ok;
    }

    /// Renders the template, read afresh so edits apply at once, into base + its extension. Logs a problem once,
    /// not on every cue.
    /// @param path The template file, UTF-8.
    /// @param base The recording's files' path without extension.
    /// @param cues The cues.
    /// @param title The document's title.
    void write_template(const std::string& path, const std::string& base,
                        const std::vector<rty::transcriber::Cue>& cues, const std::string& title) {
        std::ifstream in(std::filesystem::path(widen(path)), std::ios::binary);
        std::string tmpl((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()), error;
        std::string out = in ? rty::transcriber::render_template(cues, title, tmpl, error) : "";
        if (!in) error = "can't read it";
        if (error.empty())
            write(base + rty::transcriber::template_extension(path), out);
        else if (error != template_error_)
            LOG_WARN(log_, "template %s: %s", path.c_str(), error.c_str());
        template_error_ = error;
    }

    /// The shortcut thread: owns the global hotkey (it works while a game has focus) and flips Recording with it, on
    /// the page too (Host::set_field).
    void key_loop() {
        MSG m{};
        PeekMessageW(&m, nullptr, WM_USER, WM_USER, PM_NOREMOVE);  // makes the thread's queue
        keys_id_ = GetCurrentThreadId();
        m.message = WM_APP;  // register the shortcut first
        do {
            if (m.message == WM_HOTKEY) {
                std::lock_guard<std::mutex> lock(mutex_);
                host_.set_field("recording", recording_ ? "false" : "true");
            }
            if (m.message == WM_HOTKEY) continue;
            UnregisterHotKey(nullptr, 1);  // at start, or the shortcut changed (WM_APP)
            std::string text;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                text = shortcut_;
            }
            rty::hotkey::Combo c;
            std::string why;
            if (!rty::hotkey::parse(text, c, why) || !c.vk) continue;  // none
            if (!RegisterHotKey(nullptr, 1, c.mods | MOD_NOREPEAT, c.vk))
                LOG_WARN(log_, "the shortcut %s is taken by another app", text.c_str());
        } while (GetMessageW(&m, nullptr, 0, 0) > 0);
        UnregisterHotKey(nullptr, 1);
    }

    /// A recording and its files.
    struct Recording {
        rty::transcriber::Transcript transcript;  ///< what was said
        std::string name;                         ///< the files' name, without extension
        std::string folder;                       ///< their folder, once stopped: the setting may change
        bool dirty = false;                       ///< they are behind the transcript
        bool late = false;                        ///< text said before the stop came after it
    };

    rty::plugins::Host& host_;       ///< the app
    rty::logging::Logger log_;       ///< [Transcriber][transcriber]...
    std::mutex mutex_;               ///< guards the members below, except failing_, the threads and keys_id_
    std::condition_variable wake_;   ///< wakes the writer: a new cue, a toggle, or stop
    Recording now_;                  ///< the recording going on
    Recording before_;               ///< the one stopped last
    std::set<std::string> used_;     ///< the names given to recordings since start
    int64_t stopped_ms_ = -1;        ///< the clock at its stop; -1: no more text comes for it
    bool recording_ = false;         ///< setting: recording
    bool running_ = false;           ///< the output is on (between start and stop)
    bool stopping_ = false;          ///< the writer should end
    std::string shortcut_;           ///< setting: the shortcut, "" for none
    std::string folder_;             ///< setting: where the files go
    bool srt_ = true;                ///< setting: write .srt
    bool vtt_ = false;               ///< setting: write .vtt
    bool txt_ = true;                ///< setting: write .txt
    bool jsonl_ = false;             ///< setting: write .jsonl
    bool ass_ = false;               ///< setting: write .ass
    bool rst_ = false;               ///< setting: write .rst
    bool docx_ = false;              ///< setting: write .docx
    std::string template_;           ///< setting: the text template file, "" for none
    std::set<std::string> failing_;  ///< the writer's own: the files whose last write failed
    std::string template_error_;     ///< the writer's own: the template's last problem, "" if none
    std::atomic<DWORD> keys_id_{0};  ///< the shortcut thread, once its queue is made
    std::thread writer_;             ///< the writing thread
    std::thread keys_;               ///< the shortcut thread
};

}  // namespace

void* rty_plugin_create(rty::plugins::Host& host) { return static_cast<rty::outputs::Output*>(new Transcriber(host)); }
void rty_plugin_destroy(void* object) { delete static_cast<rty::outputs::Output*>(object); }
