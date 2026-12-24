#pragma once
/// @file
/// The Subtitles page: the theme, a live preview, the subtitle styles and every detail of the subtitle's look.
#include <windows.h>
#include <functional>
#include <map>
#include <string>
#include <vector>
#include "rty/app/controls.h"
#include "rty/app/plugin_page.h"
#include "rty/core/logging.h"
#include "rty/core/render.h"

namespace rty::app {

/// @addtogroup app
/// @{

class SettingsWindow;

/// The Subtitles page (issue #79, design #54): Theme, the preview, the style cards (From the theme, Classic,
/// Outline no box, High contrast, and Custom while the user's own changes are in use), then Text, Box behind the
/// text, Timing and Place on screen, with Spacing in the advanced part. Built with the page kit (controls.h); it
/// edits the subtitle's style directly and uses the window's theme and style functions.
class SubtitlesPage {
public:
    /// Makes the page with the style's current values.
    /// @param inst The app's instance.
    /// @param window The settings window: the page's parent, its themes and styles.
    /// @param fonts The shell's fonts; must outlive the page.
    /// @param palette The colors.
    /// @param style The subtitle's style, edited in place; must outlive the page.
    /// @param on_changed Called after each change of a detail (the subtitle redraws, the style is saved).
    /// @param pick Opens the color picker.
    /// @param parent_log The logger this one derives from.
    SubtitlesPage(HINSTANCE inst, SettingsWindow& window, const Fonts& fonts, const Palette& palette,
                  render::Style& style, std::function<void()> on_changed, PluginPage::PickColor pick,
                  const logging::Logger& parent_log);
    SubtitlesPage(const SubtitlesPage&) = delete;
    SubtitlesPage& operator=(const SubtitlesPage&) = delete;

    /// The page's window.
    /// @return The handle.
    HWND hwnd() const { return view_.hwnd(); }
    /// The page's layout, for IPC and tests.
    /// @return Its rows, as Page::describe().
    std::vector<std::string> describe() const { return view_.describe(); }
    /// Follows a theme change: the colors, the theme's choice and "From the theme"'s sample.
    /// @param palette The new colors.
    void set_palette(const Palette& palette);
    /// Shows the style and the style picked again, after they changed elsewhere (IPC, a theme, a style).
    void sync();
    /// The themes on offer changed (plugins loaded): the Theme list is filled again.
    void sync_themes();

    /// For IPC `settings-control`: what a control shows.
    /// @param key A style key ("font", "font_size", "text_color", ...).
    /// @param out Gets its value, as settings.ini has it.
    /// @return False if there's no such control.
    bool get(const std::string& key, std::string& out) const;
    /// For IPC `settings-control`: sets a control as the user would.
    /// @param key A style key.
    /// @param value Its value, as settings.ini has it.
    /// @return False if there's no such control or the value isn't one it can take.
    bool set(const std::string& key, const std::string& value);
    /// For IPC `picker open`: a color's "Change…", as if clicked.
    /// @param key The color's style key.
    /// @return False if there's no such color.
    bool pick(const std::string& key);
    /// Whether the advanced settings are shown.
    /// @return True if they are.
    bool advanced() const { return view_.advanced(); }
    /// Shows or hides the advanced settings, as the toggle does.
    /// @param on True to show them.
    void set_advanced(bool on) { view_.set_advanced(on); }
    /// Scrolls to the end, as the user would.
    void scroll_to_bottom() { view_.scroll_to_bottom(); }

    std::function<void()> on_move;   ///< "Move" was pressed: the subtitle goes into move mode
    std::function<void()> on_reset;  ///< "Reset" was pressed: the subtitle goes back to its first place

private:
    /// A detail's control, by style key.
    struct Detail {
        HWND control = nullptr;  ///< slider, drop-down, toggle or swatch
        std::string kind;        ///< "slider", "font", "steps", "toggle", "color"
    };
    /// Picks a color for a style key with the picker.
    /// @param key The key.
    void pick_color(const std::string& key);
    /// A detail changed by the user: logs it, redraws, tells the app, and shows "Custom" when it's one.
    /// @param key Its style key.
    void changed(const char* key);
    /// Fills a time or count drop-down: its steps, and the current value if it's none of them.
    /// @param key "linger_ms" or "sentences".
    void fill_steps(const std::string& key);
    /// The value a time or count drop-down's item stands for.
    /// @param key "linger_ms" or "sentences".
    /// @param item The item's place.
    /// @return The value.
    int step_value(const std::string& key, int item) const;
    /// Repaints the preview and the style cards.
    void redraw_samples();

    SettingsWindow& window_;                         ///< themes, styles, the preview
    render::Style& style_;                           ///< the subtitle's style
    std::function<void()> changed_;                  ///< after each change
    PluginPage::PickColor pick_color_;               ///< opens the color picker
    logging::Logger log_;                            ///< "subtitles-page"
    Page view_;                                      ///< the page
    HWND theme_ = nullptr;                           ///< the Theme drop-down
    std::vector<std::string> theme_ids_;             ///< its items' theme ids, "system" first
    HWND preview_ = nullptr;                         ///< the preview block
    std::vector<HWND> cards_;                        ///< the style cards
    std::vector<std::string> card_ids_;              ///< their style ids, "custom" last
    std::map<std::string, Detail> details_;          ///< by style key
    std::vector<std::wstring> fonts_list_;           ///< the Font drop-down's items
    std::map<std::string, std::vector<int>> steps_;  ///< a drop-down's values now, by style key
    Page::RowId stay_row_ = -1;                      ///< "How long a sentence stays"
    Page::RowId sentences_row_ = -1;                 ///< "Sentences on screen"
    Page::RowId advanced_row_ = -1;                  ///< "Show advanced settings"
    Page::RowId curve_row_ = -1;                     ///< "Unsure words stay longer"'s curve (issue #278)
    Page::RowId middle_row_ = -1;                    ///< its "Middle point"
    Page::RowId steepness_row_ = -1;                 ///< its "Steepness"
    HWND curve_ = nullptr;                           ///< the curve
    HWND middle_ = nullptr;                          ///< the "Middle point" slider
    HWND see_through_ = nullptr;                     ///< the box color's alpha, as "see-through"
    bool syncing_ = false;                           ///< true while sync() sets controls: not the user's changes
};

/// @}

}  // namespace rty::app
