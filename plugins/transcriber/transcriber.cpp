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
#include <thread>
#include "rty/core/hotkey.h"
#include "rty/core/utf8.h"
#include "rty/plugins/plugin_api.h"
#include "transcript.h"

namespace {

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
        if (recording_ && transcript_.on_result(r, now_ms())) {
            dirty_ = true;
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
            if (running_ && on) begin();
            dirty_ = running_;  // a stop writes once more, so nothing is left out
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
        transcript_.start(now_ms());
        name_ = stamp();
        LOG_INFO(log_, "recording to %s", (folder_ + "\\" + name_).c_str());
    }

    /// The writing thread: rewrites the recording's files whenever it changed. Whole files, written to a temporary
    /// file and renamed, so a crash never leaves half of one.
    /// shortcut: every file is rewritten per cue (O(cues)); fine for hours of talk, append if it ever isn't.
    void write_loop() {
        std::unique_lock<std::mutex> lock(mutex_);
        while (true) {
            wake_.wait(lock, [this] { return dirty_ || stopping_; });
            if (dirty_) {
                dirty_ = false;
                auto cues = transcript_.cues();
                std::string base = folder_ + "\\" + name_;
                bool srt = srt_, vtt = vtt_, txt = txt_, jsonl = jsonl_, ass = ass_, rst = rst_, docx = docx_;
                std::string title = "Transcript " + name_;
                bool last = !recording_;  // the write after a stop
                std::string tmpl = template_;
                lock.unlock();
                auto lines = rty::transcriber::split_sentences(cues);  // for the files with a time on every line
                if (srt) write(base + ".srt", rty::transcriber::srt(lines));
                if (vtt) write(base + ".vtt", rty::transcriber::vtt(lines));
                if (txt) write(base + ".txt", rty::transcriber::text(cues));
                if (jsonl) write(base + ".jsonl", rty::transcriber::jsonl(lines));
                if (ass) write(base + ".ass", rty::transcriber::ass(lines));
                if (rst) write(base + ".rst", rty::transcriber::rst(cues, title));
                if (docx) write(base + ".docx", rty::transcriber::docx(cues, title));
                if (!tmpl.empty()) write_template(tmpl, base, lines, title);
                if (last) LOG_INFO(log_, "recording stopped: %zu cues in %s", cues.size(), base.c_str());
                lock.lock();
            }
            if (stopping_ && !dirty_) return;
        }
    }

    /// Writes one file whole. Logs only when writing starts or stops working.
    /// @param path UTF-8.
    /// @param body The file's bytes.
    void write(const std::string& path, const std::string& body) {
        std::filesystem::path file(widen(path)), tmp(widen(path + ".tmp"));
        std::error_code ec;
        std::filesystem::create_directories(file.parent_path(), ec);
        bool ok;
        {
            std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
            ok = out.write(body.data(), (std::streamsize)body.size()).good();
        }
        if (ok) std::filesystem::rename(tmp, file, ec);
        ok = ok && !ec;
        if (ok == failing_) {
            if (ok)
                LOG_INFO(log_, "writing %s again", path.c_str());
            else
                LOG_WARN(log_, "can't write %s", path.c_str());
        }
        failing_ = !ok;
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

    rty::plugins::Host& host_;                 ///< the app
    rty::logging::Logger log_;                 ///< [Transcriber][transcriber]...
    std::mutex mutex_;                         ///< guards the members below, except failing_, the threads and keys_id_
    std::condition_variable wake_;             ///< wakes the writer: a new cue, a toggle, or stop
    rty::transcriber::Transcript transcript_;  ///< the recording
    std::string name_;                         ///< the recording's file name, without extension
    bool recording_ = false;                   ///< setting: recording
    bool running_ = false;                     ///< the output is on (between start and stop)
    bool dirty_ = false;                       ///< the files are behind the transcript
    bool stopping_ = false;                    ///< the writer should end
    std::string shortcut_;                     ///< setting: the shortcut, "" for none
    std::string folder_;                       ///< setting: where the files go
    bool srt_ = true;                          ///< setting: write .srt
    bool vtt_ = false;                         ///< setting: write .vtt
    bool txt_ = true;                          ///< setting: write .txt
    bool jsonl_ = false;                       ///< setting: write .jsonl
    bool ass_ = false;                         ///< setting: write .ass
    bool rst_ = false;                         ///< setting: write .rst
    bool docx_ = false;                        ///< setting: write .docx
    std::string template_;                     ///< setting: the text template file, "" for none
    bool failing_ = false;                     ///< the writer's own: the last write failed
    std::string template_error_;               ///< the writer's own: the template's last problem, "" if none
    std::atomic<DWORD> keys_id_{0};            ///< the shortcut thread, once its queue is made
    std::thread writer_;                       ///< the writing thread
    std::thread keys_;                         ///< the shortcut thread
};

}  // namespace

void* rty_plugin_create(rty::plugins::Host& host) { return static_cast<rty::outputs::Output*>(new Transcriber(host)); }
void rty_plugin_destroy(void* object) { delete static_cast<rty::outputs::Output*>(object); }
