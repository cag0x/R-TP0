/// @file
/// The subtitle-file example plugin: keeps a text file with the same sentences as the subtitle. A streaming program
/// such as OBS can show that file. It shows three things a real output needs: following the subtitle's own settings,
/// slow work on a thread of its own, and a start() that fails with a reason. To make it yours: change its name in
/// CMakeLists.txt first, then write(), for example to send the text somewhere instead.
#include <windows.h>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>
#include "rty/outputs/subtitle_text.h"  // the subtitle's own rules: which sentences it shows
#include "rty/plugins/plugin_api.h"

namespace {

using rty::plugins::Field;
using Clock = std::chrono::steady_clock;

/// The plugin's object. The app calls it on its UI thread; run() is a thread of our own.
class SubtitleFile : public rty::outputs::Output {
public:
    /// Registers the settings page.
    /// @param host What the app offers the plugin.
    explicit SubtitleFile(rty::plugins::Host& host) : host_(host), log_(host.log()) {
        rty::plugins::SettingsPage page;
        page.title = "Subtitle file";
        page.description =
            "While this is on, what people say is written to a file on your disk. The file is deleted when you turn "
            "it off";
        Field folder{"folder", "Folder", Field::Type::Folder, ""};
        folder.description = "Where the file goes. A change counts the next time you turn this on";
        Field name{"name", "File name", Field::Type::Text, "subtitle.txt"};
        name.description = "A new file: one that's already there is never changed";
        page.fields = {folder, name};
        page.on_change = [this](const std::string& key, const std::string& value) {
            if (key == "folder") folder_ = value;
            if (key == "name") name_ = value;
        };
        host.register_settings_page(page);
    }
    /// Stops the thread if it still runs.
    ~SubtitleFile() override { stop(); }

    /// Makes the file and starts the thread. The app shows that a failed output couldn't start; why is for the log, so
    /// say there what the user can do. Making one file is quick enough for the UI thread.
    /// @return False if there's no folder, or the file can't be made.
    bool start() override {
        if (folder_.empty()) {
            LOG_ERROR(log_, "no folder yet: choose one on the Subtitle file page");
            return false;
        }
        path_ = rty::widen(folder_ + "\\" + name_);
        // CREATE_NEW never opens a file that's already there, so nothing of the user's is ever overwritten.
        file_ = CreateFileW(path_.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_NEW, 0, nullptr);
        if (file_ == INVALID_HANDLE_VALUE) {
            DWORD error = GetLastError();
            if (error == ERROR_FILE_EXISTS)
                LOG_ERROR(log_, "%s is already there: delete it, or choose another name", rty::narrow(path_).c_str());
            else
                LOG_ERROR(log_, "can't make %s (Windows error %lu)", rty::narrow(path_).c_str(), error);
            return false;
        }
        text_ = rty::outputs::SubtitleText();
        stopping_ = false;
        thread_ = std::thread([this] { run(); });
        return true;
    }

    /// Takes the result and wakes the thread; never waits for the disk.
    /// @param result The result: partial ones too, since the subtitle shows them.
    void on_result(const rty::models::Result& result) override {
        rty::plugins::Subtitle subtitle = host_.subtitle();  // only on the UI thread, so here and not in run()
        std::lock_guard<std::mutex> lock(mutex_);
        linger_ = std::chrono::milliseconds(subtitle.linger_ms);
        text_.set_keep(subtitle.sentences);
        changed_ = Clock::now();  // every result restarts the linger time, as on the screen, also one without news
        if (!text_.apply(result)) return;
        dirty_ = true;
        wake_.notify_one();
    }

    /// Ends the thread and deletes the file.
    void stop() override {
        if (!thread_.joinable()) return;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stopping_ = true;
        }
        wake_.notify_one();
        thread_.join();
        CloseHandle(file_);
        if (!DeleteFileW(path_.c_str()))
            LOG_WARN(log_, "can't delete %s (Windows error %lu)", rty::narrow(path_).c_str(), GetLastError());
    }

private:
    /// The thread: writes the text when it changed, and drops old sentences when the subtitle does.
    void run() {
        std::unique_lock<std::mutex> lock(mutex_);
        while (!stopping_) {
            if (linger_.count() > 0 && !text_.empty() && Clock::now() - changed_ >= linger_) {
                text_.drop_oldest();
                changed_ = Clock::now();  // the next sentence gets its own time
                dirty_ = true;
            }
            if (dirty_) {
                dirty_ = false;
                std::string text = text_.text();
                lock.unlock();  // the UI thread never waits for the disk
                write(text);
                lock.lock();
            } else {
                wake_.wait_for(lock, std::chrono::milliseconds(100));  // also the linger time's clock
            }
        }
    }

    /// Puts the text in the file, in place of what it held.
    /// shortcut: a reader can catch it half written; write another file and rename it if that ever matters.
    /// @param text UTF-8.
    void write(const std::string& text) {
        DWORD written = 0;
        SetFilePointer(file_, 0, nullptr, FILE_BEGIN);
        if (!WriteFile(file_, text.data(), (DWORD)text.size(), &written, nullptr) || !SetEndOfFile(file_))
            LOG_WARN(log_, "can't write the file (Windows error %lu)", GetLastError());
    }

    rty::plugins::Host& host_;            ///< the app
    const rty::logging::Logger& log_;     ///< tagged [subtitle-file][Plugins][App]
    std::string folder_, name_;           ///< the settings: where the file goes
    std::wstring path_;                   ///< the file, while the output is on
    HANDLE file_ = INVALID_HANDLE_VALUE;  ///< it, open
    std::thread thread_;                  ///< runs run() while the output is on
    std::mutex mutex_;                    ///< guards what follows, which both threads use
    std::condition_variable wake_;        ///< wakes the thread: new text, or stop
    rty::outputs::SubtitleText text_;     ///< what the subtitle shows
    std::chrono::milliseconds linger_{};  ///< the subtitle's linger time; 0: sentences stay
    Clock::time_point changed_;           ///< when the linger time last started
    bool dirty_ = false;                  ///< the file is behind the text
    bool stopping_ = false;               ///< the thread should end
};

}  // namespace

void* rty_plugin_create(rty::plugins::Host& host) { return static_cast<rty::outputs::Output*>(new SubtitleFile(host)); }
void rty_plugin_destroy(void* object) { delete static_cast<rty::outputs::Output*>(object); }
