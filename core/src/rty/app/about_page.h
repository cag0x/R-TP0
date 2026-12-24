/// @file
/// The About and help page (issue #79): the version, help, privacy, starting with Windows and licenses.
/// @ingroup app
#pragma once
#include <windows.h>
#include <functional>
#include <string>
#include <vector>
#include "rty/app/controls.h"

namespace rty::app {

/// @addtogroup app
/// @{

/// The About and help page, built with the page kit. Its links open outside the app (the browser, Explorer, the
/// user's text editor); IPC asks for a link's target instead of opening it, so tests never open windows.
class AboutPage {
public:
    /// What the page shows and where it keeps "Start with Windows".
    struct Setup {
        std::wstring version;                   ///< the app's version, "0.1.0"
        std::function<std::wstring()> details;  ///< Copy details' text: nothing said, no paths, no device names
        std::wstring notices;                   ///< THIRD_PARTY_NOTICES.txt next to the app
        std::wstring log_dir;                   ///< the folder of run.log
        std::wstring run_key;    ///< the HKCU key holding "Start with Windows" (Windows' Run key; a test key in tests)
        std::wstring run_value;  ///< its value's name, "R-TP0" as the installer writes it
        /// The HKCU key where Task Manager and Windows Settings keep an app's start turned off (Windows'
        /// `Explorer\StartupApproved\Run`; a test key in tests): a value named run_value whose first byte is odd.
        std::wstring approved_key;
        std::function<std::wstring()> listen_keys;  ///< the Start/stop shortcut ("Ctrl+Alt+L"), "" if none
        std::function<void()> report;               ///< Report a problem: opens its window
        std::function<void()> run_setup;            ///< Set up again's Set up button: opens the first run (issue #81)
    };

    /// Makes the page (hidden).
    /// @param inst The app's instance.
    /// @param parent The settings window.
    /// @param fonts The window's fonts.
    /// @param palette The theme's colors.
    /// @param setup What it shows.
    AboutPage(HINSTANCE inst, HWND parent, const Fonts& fonts, const Palette& palette, Setup setup);
    /// Frees the logo.
    ~AboutPage();
    AboutPage(const AboutPage&) = delete;
    AboutPage& operator=(const AboutPage&) = delete;

    /// The page's window.
    /// @return It.
    HWND hwnd() const { return view_.hwnd(); }
    /// Follows a theme change.
    /// @param palette The new colors.
    void set_palette(const Palette& palette) { view_.set_palette(palette); }
    /// The page's rows, for IPC and tests.
    /// @return Page::describe()'s lines.
    std::vector<std::string> describe() const { return view_.describe(); }

    /// Brings what can change elsewhere up to date: the Start/stop key, Start with Windows; when it's shown.
    void refresh();
    /// Presses Set up again's Set up button: opens the first run.
    /// @return False when the app gave the page no first run.
    bool run_setup() const;

    /// Where a link or button leads, for IPC: `whats-new`, `guide` (web pages), `notices` (a file),
    /// `log-folder` (a folder).
    /// @param name The link's name.
    /// @return The URL or path; "" for an unknown name.
    std::wstring target(const std::string& name) const;
    /// Whether R-TP0 starts with Windows: the Run value exists.
    /// @return True if it does.
    bool autostart() const;
    /// Turns starting with Windows on (the Run value, this exe's quoted path) or off (no value), as the toggle does.
    /// @param on Start with Windows.
    /// @return False if the registry refused.
    bool set_autostart(bool on);
    /// Copy details' text.
    /// @return It.
    std::wstring details() const { return setup_.details(); }
    /// Copies the details to the clipboard, as the button does; the row then says to check them before posting.
    /// @return False if the clipboard couldn't be opened.
    bool copy_details();
    /// The Copy details row's description now ("Copied. ..." after a copy), for IPC and tests.
    /// @return It.
    const std::wstring& details_note() const { return details_note_; }

private:
    /// Start with Windows' description, with the Start/stop key if one is set (greta, H1).
    /// @return It.
    std::wstring start_text() const;
    /// Opens a link's target with the shell (browser, Explorer, the editor for .txt).
    /// @param name The link's name, as for target().
    void open(const std::string& name) const;

    Setup setup_;                 ///< what it shows
    Page view_;                   ///< the page
    Page::RowId details_row_;     ///< "Something doesn't work"
    HWND autostart_ = nullptr;    ///< the Start with Windows toggle
    Page::RowId start_row_ = -1;  ///< Start with Windows' row
    HICON logo_ = nullptr;        ///< the app icon on the top card
    std::wstring details_note_;   ///< the details row's description now
};

/// @}

}  // namespace rty::app
