#pragma once
/// @file
/// The Report a problem window (issue #79, greta's design): what went wrong in the user's words, what's sent with
/// it, then GitHub's bug form filled in. Never a log or a crash file.
#include <windows.h>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "rty/app/controls.h"

namespace rty::app {

/// @addtogroup app
/// @{

/// A small window on the page kit, opened from About and help, the tray and Home's crash bar.
class ReportWindow {
public:
    /// What the window reports.
    struct Setup {
        std::string version;                    ///< the app's version, "0.1.0"
        std::function<std::string()> details;   ///< Copy details' text, UTF-8: nothing said, no paths, no devices
        std::function<std::wstring()> warning;  ///< Home's warning not yet fixed or closed, or ""
    };

    /// Makes the window (hidden).
    /// @param inst The app's instance.
    /// @param fonts The app's fonts.
    /// @param palette The theme's colors.
    /// @param setup What it reports.
    ReportWindow(HINSTANCE inst, const Fonts& fonts, const Palette& palette, Setup setup);
    /// Closes it.
    ~ReportWindow();
    ReportWindow(const ReportWindow&) = delete;             ///< not copyable
    ReportWindow& operator=(const ReportWindow&) = delete;  ///< not copyable

    /// Shows it empty, the details folded, centered on its owner (or on the screen the cursor is on).
    /// @param owner The settings window, or nullptr from the tray or Home.
    void show(HWND owner);
    /// Hides it.
    void close();
    /// Whether it's shown.
    /// @return True while shown.
    bool visible() const { return IsWindowVisible(wnd_) != FALSE; }
    /// Follows the theme.
    /// @param palette The new colors.
    void set_palette(const Palette& palette);
    /// Tab, Esc and Enter as in a dialog; call from the message loop.
    /// @param msg The message.
    /// @return True if it was handled.
    bool translate(MSG& msg);

    /// The rows as IPC `page` lists them.
    /// @return A line per row.
    std::vector<std::string> describe() const { return page_ ? page_->describe() : std::vector<std::string>{}; }
    /// Types into What went wrong, for IPC and tests.
    /// @param text The text.
    void set_what(const std::wstring& text);
    /// Opens or folds What's sent with it.
    /// @param open Open it.
    void expand(bool open);
    /// Copy the report: puts the report on the clipboard, whole, for an email or a forum post; the line under the
    /// buttons then says so until the text changes.
    /// @return False if there's no text yet or the clipboard couldn't be filled.
    bool copy();
    /// Whether Continue on GitHub and Copy the report can be pressed: What went wrong has text.
    /// @return True if so.
    bool can_continue() const;
    /// The URL Continue on GitHub opens now.
    /// @return It.
    std::string url() const;
    /// What's sent with it: the warning on top if there is one, then the details.
    /// @return The text, UTF-8.
    std::string sent() const;
    /// The window, for screenshots.
    /// @return Its handle.
    HWND hwnd() const { return wnd_; }

private:
    /// Builds the page afresh: empty text, the details folded.
    void build();
    /// Fits the window around the page's content.
    /// @param content The content's height.
    void fit(int content);
    /// Follows What went wrong's text: the buttons greyed or not, the line under them.
    void update();
    /// Opens the URL and closes.
    void go();
    /// The window's procedure; forwards to handle().
    /// @wndproc
    static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    /// The window's messages.
    /// @winmsg
    LRESULT handle(UINT msg, WPARAM wp, LPARAM lp);

    HINSTANCE inst_;              ///< the app's instance
    const Fonts& fonts_;          ///< the app's fonts
    Palette palette_;             ///< the colors
    Setup setup_;                 ///< what it reports
    HWND wnd_ = nullptr;          ///< the window
    std::unique_ptr<Page> page_;  ///< its contents
    HWND what_ = nullptr;         ///< What went wrong
    HWND expander_ = nullptr;     ///< What's sent with it
    HWND continue_ = nullptr;     ///< Continue on GitHub
    HWND copy_ = nullptr;         ///< Copy the report
    Page::RowId status_ = -1;     ///< the line under the buttons: copied, or too long for the link
    bool copied_ = false;         ///< copied since the text last changed
    std::wstring status_text_;    ///< the line under the buttons as shown, "" while hidden
    std::wstring text_;           ///< What went wrong's text
};

/// @}

}  // namespace rty::app
