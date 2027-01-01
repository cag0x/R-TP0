#pragma once
/// @file
/// The settings pages' kit (issue #79, SPEC section 2): a scrolling page of groups, each a heading and a card of
/// rows (label, description, controls on the right), with the design's toggle, slider, drop-down, number box, swatch
/// and buttons, nested rows, an info bar and the page's "Show advanced settings". Native controls where Windows has
/// them (screen readers know them), drawn in the palette; the toggle and the slider are custom-drawn native ones.
/// @ingroup app
#include <windows.h>
#include <commctrl.h>
#include <functional>
#include <string>
#include <vector>
#include "rty/app/shell.h"

namespace rty::app {

/// @addtogroup app
/// @{

/// What "Show advanced settings" says it shows: up to three of the settings behind it ("Processor threads, clips
/// at once, and more"), or a general line when there are none or they'd make it too long.
/// @param names The advanced settings' labels, in order.
/// @return The toggle's description.
std::wstring advanced_text(const std::vector<std::wstring>& names);

/// A settings page. Build it top to bottom: group(), then row() and the row's controls (add_*), then arrange().
/// It handles its own messages: control callbacks run on the UI thread when the user changes a control (never when
/// the code sets one).
class Page {
public:
    /// The kind of message the info bar at the top shows.
    enum class Info {
        None,     ///< no bar
        Message,  ///< blue: something to know
        Warning,  ///< yellow: something to fix
        Error,    ///< red: something broke
    };
    /// A row's place on the page, from row().
    using RowId = int;

    /// Makes the page (hidden) as a child of parent.
    /// @param inst The app.
    /// @param parent The window it sits in.
    /// @param fonts The shell's fonts; must outlive the page.
    /// @param palette The colors.
    Page(HINSTANCE inst, HWND parent, const Fonts& fonts, const Palette& palette);
    /// Destroys the window and its controls.
    ~Page();
    Page(const Page&) = delete;
    Page& operator=(const Page&) = delete;

    /// The page's window.
    /// @return It.
    HWND hwnd() const { return wnd_; }
    /// Follows a theme change: colors, the controls' dark or light style.
    /// @param palette The new colors.
    void set_palette(const Palette& palette);

    /// Starts a group: its rows go into one card under the heading.
    /// @param heading The heading; "" for none (a page's first group).
    /// @param advanced Shown only while the page's "Show advanced settings" is on.
    /// @param bare No card: its rows sit on the page's background (a dialog's buttons).
    void group(const std::wstring& heading, bool advanced = false, bool bare = false);
    /// The height everything on the page takes, as last arranged: a dialog sizes itself to it.
    /// @return It, in pixels.
    int content_height() const { return height_; }
    /// Called with the new content height when it changes (an expander opened): a dialog fits itself to it.
    std::function<void(int)> height_changed;
    /// Adds a row to the current group.
    /// @param label Its label; it also names the row's controls for screen readers.
    /// @param description One line in plain words under the label (it wraps); "" for none.
    /// @param parent A row with a toggle: this row is nested under it (indented) and shows only while it's on; -1
    ///        for none.
    /// @param icon A glyph of the icon font (Segoe Fluent Icons or MDL2 Assets) before the label; 0 for none.
    /// @return The row.
    RowId row(const std::wstring& label, const std::wstring& description, RowId parent = -1, wchar_t icon = 0);
    /// Names a row for code that looks for it (Find a setting), whatever language its label is in.
    /// @param row The row.
    /// @param id Its ID: a setting's key, `<page>.<key>` for a plugin page's, or the plugin the row stands for.
    void set_id(RowId row, const std::string& id) { rows_[row].id = id; }

    /// A toggle switch with "On"/"Off" beside it.
    /// @param row Its row.
    /// @param on Its state.
    /// @param changed Called with the new state when the user flips it.
    /// @return The control (a check box: BM_GETCHECK, BM_SETCHECK).
    HWND add_toggle(RowId row, bool on, std::function<void(bool)> changed);
    /// A drop-down, as wide as its longest item (at least 220 px); its open list shows whole items.
    /// @param row Its row.
    /// @param items The items.
    /// @param selected The selected one's place, or -1.
    /// @param changed Called with the picked place.
    /// @return The control (a combo box).
    HWND add_dropdown(RowId row, const std::vector<std::wstring>& items, int selected,
                      std::function<void(int)> changed);
    /// A slider with its value at the right.
    /// @param row Its row.
    /// @param min The smallest value.
    /// @param max The largest value.
    /// @param value Its value.
    /// @param text What a value shows as ("28", "15%", "Thin").
    /// @param changed Called with the new value while the user drags it.
    /// @return The control (a trackbar: TBM_GETPOS, TBM_SETPOS; call slider_moved() after TBM_SETPOS).
    HWND add_slider(RowId row, int min, int max, int value, std::function<std::wstring(int)> text,
                    std::function<void(int)> changed);
    /// A text box.
    /// @param row Its row.
    /// @param width Its width at 100 %.
    /// @param number Digits (and a minus sign) only.
    /// @param text Its text.
    /// @param changed Called with the text as the user types.
    /// @param lines More than 1: a box of that many lines across the card, under the row's label (width is ignored).
    /// @param placeholder Grey text shown while it's empty ("For example: ..."), also while focused.
    /// @return The control (an edit box).
    HWND add_edit(RowId row, int width, bool number, const std::wstring& text,
                  std::function<void(const std::wstring&)> changed, int lines = 1,
                  const std::wstring& placeholder = L"");
    /// Calls `left` when an edit loses the focus: where its text is taken whole, not at every key (#205).
    /// @param edit An edit from add_edit().
    /// @param left What to do.
    void on_leave(HWND edit, std::function<void()> left);
    /// Text beside the controls: a unit after a number box, a path.
    /// @param row Its row.
    /// @param text The text.
    /// @param width Its width at 100 %; 0 to fit the text.
    /// @param path Shorten it in the middle with "…" (a path), with the whole text as its tooltip.
    /// @return The control (a static).
    HWND add_text(RowId row, const std::wstring& text, int width = 0, bool path = false);
    /// A button.
    /// @param row Its row.
    /// @param text Its text ("Change…" for one that opens a dialog).
    /// @param clicked Called when it's pressed.
    /// @param accent The page's main action (the accent color).
    /// @return The control.
    /// @param external It opens outside the app (a web page): the "open in new window" glyph after its text.
    HWND add_button(RowId row, const std::wstring& text, std::function<void()> clicked, bool accent = false,
                    bool external = false);
    /// A chevron at the row's left that opens and closes it: the rows nested under it show only while it's open
    /// ("What's sent with it"). A click anywhere on the row does the same.
    /// @param row Its row.
    /// @param open Open at first.
    /// @return The control (a button).
    HWND add_expander(RowId row, bool open = false);
    /// Makes a multi-line text box read-only, with a scroll bar: text to read and copy, not to change.
    /// @param edit It, as add_edit() returned it.
    void set_read_only(HWND edit);
    /// Whether an expander is open.
    /// @param expander It, as add_expander() returned it.
    /// @return True while open.
    bool is_open(HWND expander) const;
    /// A pill: short text on a rounded ground. Plain, at the row's right ("✓ Downloaded", "181 MB"); or a badge
    /// right after the row's name, tinted in the accent ("Recommended"; greta, D10).
    /// @param row Its row.
    /// @param text Its text, also its name for screen readers.
    /// @param badge True for a badge.
    /// @return The control.
    HWND add_pill(RowId row, const std::wstring& text, bool badge = false);
    /// A small owner-drawn area: a color swatch, key chips.
    /// @param row Its row.
    /// @param width Its width at 100 %.
    /// @param name Its name for screen readers.
    /// @param paint Paints it.
    /// @return The control (a static: InvalidateRect it to repaint).
    HWND add_drawn(RowId row, int width, const std::wstring& name,
                   std::function<void(HDC, const RECT&, const Palette&)> paint);
    /// A shortcut as key chips ("Ctrl" "Alt" "U") with "Change…": it then takes the next keys pressed; Esc or the
    /// button, now "Cancel", cancels; Backspace clears.
    /// Changes a row's label after the page is built ("R-TP0 is off" -> "Listening").
    /// @param row The row.
    /// @param text The new label.
    void set_label(RowId row, const std::wstring& text);
    /// Changes a row's description after the page is built ("Now: Speakers"), making one if it had none; the row
    /// grows or shrinks to fit. "" removes it.
    /// @param row The row.
    /// @param text The new description.
    void set_description(RowId row, const std::wstring& text);
    /// Shows or hides a row after the page is built (Report a problem's line under its buttons); the page closes up.
    /// @param row The row.
    /// @param shown False to hide it.
    void show_row(RowId row, bool shown);
    /// Greys a control out while it does nothing, its row's label and unit too, or makes it active again. A number box
    /// turns read-only rather than disabled: Windows draws a disabled one's text too faint on dark.
    /// @param control The control.
    /// @param greyed Greyed out.
    void set_greyed(HWND control, bool greyed);
    /// A row's label, to make it a live region (announce()).
    /// @param row The row.
    /// @return Its label's window.
    HWND label_of(RowId row) const { return rows_[row].label; }
    /// Puts a control at its row's left instead of its right: a dialog's button that stands apart from the others
    /// (Copy the report, left of Cancel and Continue on GitHub).
    /// @param control It, as add_button() returned it.
    void to_left(HWND control);
    /// A radio button at the left of the row, before its label: the rows of a group with one make a set (radio
    /// cards), and a click anywhere on the row picks it.
    /// @param row Its row.
    /// @param selected It's the one picked.
    /// @param chosen Called when the user picks it.
    /// @return The control (a radio button; pick it from code with set_radio()).
    HWND add_radio(RowId row, bool selected, std::function<void()> chosen);
    /// Picks a radio button of a set, as the code's choice: no callback.
    /// @param radio The radio button.
    void set_radio(HWND radio);
    /// A chevron at the right: the row leads somewhere (another page, a dialog); a click anywhere on it opens it.
    /// @param row Its row.
    /// @param opened Called when the user opens it.
    /// @param external It opens outside the app (a web page, a folder): an "open in new window" arrow instead.
    /// @return The control (a button named by the row's label).
    HWND add_link(RowId row, std::function<void()> opened, bool external = false);
    /// A shortcut as key chips ("Ctrl" "Alt" "U") with "Change…": it then takes the next keys pressed; Esc cancels,
    /// Backspace clears.
    /// @param row Its row.
    /// @param keys The shortcut as hotkey::format() writes it; "" for none.
    /// @param changed Called with the new keys ("" for none) after the user pressed them.
    /// @return The chips (their window text is the shortcut, for screen readers; set it with set_keys()).
    HWND add_keys(RowId row, const std::string& keys, std::function<void(const std::string&)> changed);
    /// Shows a shortcut in key chips, ending a capture.
    /// @param chips The chips, from add_keys().
    /// @param keys The shortcut; "" for none.
    void set_keys(HWND chips, const std::string& keys);
    /// Starts taking keys, as "Change…" does.
    /// @param chips The chips, from add_keys().
    /// @return The button's text now ("Cancel"), for IPC.
    std::wstring capture_keys(HWND chips);

    /// Updates a slider's value text after the code moved it (TBM_SETPOS).
    /// @param slider The slider.
    void slider_moved(HWND slider);
    /// Refits a drop-down after its items changed.
    /// @param dropdown The drop-down.
    void fit_dropdown(HWND dropdown);

    // The code changes a control with these, not with Windows messages: no callback runs, unless said so.
    /// Switches a toggle, check box or radio button on or off, and redraws it.
    /// @param control The control.
    /// @param on Its new state.
    void set_on(HWND control, bool on);
    /// Gives a drop-down new items, and refits it, unless it has those already: an open list stays open.
    /// @param dropdown The drop-down.
    /// @param items The items.
    /// @return It changed: call arrange(), since its width may have changed.
    bool set_items(HWND dropdown, const std::vector<std::wstring>& items);
    /// Selects a drop-down's item.
    /// @param dropdown The drop-down.
    /// @param at The item's place; -1 for none.
    void select(HWND dropdown, int at);
    /// Moves a slider and updates its value text.
    /// @param slider The slider.
    /// @param value Its new value.
    void set_value(HWND slider, int value);
    /// Sets a control's text: a button's, a text box's, a static's.
    /// @param control The control.
    /// @param text The text.
    void set_text(HWND control, const std::wstring& text);
    /// A window's text.
    /// @param wnd The window.
    /// @return Its text.
    static std::wstring text_of(HWND wnd);
    /// Draws a control again, after what it shows changed (a color swatch, a button's text).
    /// @param control The control.
    void redraw(HWND control);
    /// Does what a click on a button or toggle does, as when the user clicks it: its callback runs. For IPC.
    /// @param control The button or toggle (set a toggle's state first with set_on()).
    void click(HWND control);
    /// How a row's drop-down is drawn, for IPC and tests: "box=32 item=36 visible=10 owner-drawn picked=<text>",
    /// the heights at 100 %.
    /// @param label The row's label, any case.
    /// @return It, or "" if no shown row with that label has a drop-down.
    std::string dropdown_state(const std::string& label);

    /// Adds the "Show advanced settings" row; the advanced groups go after it.
    /// @param description What the advanced settings are about.
    /// @param changed Called after the user flipped it.
    /// @return The row, to change its description.
    RowId advanced_row(const std::wstring& description, std::function<void(bool)> changed = nullptr);
    /// Whether the page has advanced settings.
    /// @return True if advanced_row() was added.
    bool has_advanced() const { return advanced_toggle_ != nullptr; }
    /// Whether the advanced settings are shown.
    /// @return True if they are.
    bool advanced() const { return advanced_; }
    /// Shows or hides the advanced settings, as the toggle does.
    /// @param on Shown.
    void set_advanced(bool on);

    /// Shows a message at the top of the page, or hides it.
    /// @param kind Its kind; None hides it.
    /// @param text What happened and what to do, in plain words.
    /// @param title A bold first line ("5 plugins couldn't start"), or "" for none.
    /// @param action A button at the bar's right that fixes it ("Try again"), or "" for none.
    /// @param on_action Called when it's clicked.
    /// @param on_close Given: a ✕ closes the bar, then this is called.
    /// @param details The technical reason, folded away under "Details" below the text, or "" for no fold.
    void info(Info kind, const std::wstring& text, const std::wstring& title = L"", const std::wstring& action = L"",
              std::function<void()> on_action = nullptr, std::function<void()> on_close = nullptr,
              const std::wstring& details = L"");
    /// Clicks the info bar's button, its ✕ or its "Details" fold, as the user would (IPC, tests).
    /// @param which "button", "close" or "details".
    /// @return False if the bar has no such button.
    bool info_click(const std::string& which);
    /// The info bar's text, for IPC and tests.
    /// @return It, or "" when hidden.
    const std::wstring& info_text() const { return info_text_; }

    /// Lays the rows out for the page's width and scroll position; call after building, and after a row's controls
    /// changed size. The page calls it itself on resizing and scrolling.
    void arrange();
    /// Scrolls to the end, as the user would.
    void scroll_to_bottom();
    /// A muted line under the last card, about the page as a whole ("Plugins that send subtitles somewhere else appear
    /// here").
    /// @param text The line; "" for none.
    void footnote(const std::wstring& text);
    /// A row as Find a setting searches it (SPEC section 1a).
    struct Entry {
        int row = 0;                        ///< its place, for reveal()
        std::string id;                     ///< what set_id() gave it, or ""
        std::wstring group;                 ///< its group's heading, or ""
        std::wstring label;                 ///< its name (cards: their heading)
        std::wstring description;           ///< its description, or ""
        std::vector<std::wstring> choices;  ///< its drop-down's choices, or the cards' names
        bool advanced = false;              ///< shown only with "Show advanced settings"
    };
    /// Every row a user can find, shown or not (a block, the preview, isn't one).
    /// @return The rows.
    std::vector<Entry> entries() const;
    /// Brings a row into view as Find a setting opens it: the advanced settings on if it's one of them, scrolled to,
    /// its outline flashed once, the keyboard in its first control (a link row: its link). A nested row whose parent
    /// is off shows its parent.
    /// @param row The row's place (Entry::row).
    void reveal(int row);
    /// The row whose outline flashes now, for tests.
    /// @return Its place, or -1.
    int flashing() const { return flash_; }
    /// The page a window is, if it's one.
    /// @param wnd The window.
    /// @return The page, or nullptr.
    static Page* of(HWND wnd);
    /// Scrolls so a row is at the top (IPC `scroll`, for checking what's below the fold).
    /// @param label A row's label or a group's heading, any case; "top" or "bottom" for the ends.
    /// @return False if no row shown has that label.
    bool scroll_to(const std::string& label);
    /// Scrolls as little as it takes to show the row of a control that got the keyboard's focus (#244).
    /// @param control One of the page's controls; nothing happens for any other window.
    void keep_in_view(HWND control);
    /// The shown rows, for IPC and tests: "<group> › <label>: <kinds of its controls>", nested ones with "  "; first
    /// "intro: <text>" if the page has an intro.
    /// @return One line per shown row.
    std::vector<std::string> describe() const;

    /// Shows a picture in a row's icon place, before the label, instead of a glyph (the app's logo on About).
    /// @param row The row.
    /// @param icon The picture; the page doesn't free it.
    void set_row_image(RowId row, HICON icon);
    /// A paragraph above everything else on the page, in muted text on the page's background: what the page is for.
    /// @param text It, in plain words; it wraps.
    void intro(const std::wstring& text);
    /// A full-width drawn area without a card, as a group of its own (the Subtitles page's preview).
    /// @param height Its height at 100 %.
    /// @param name Its name, for screen readers and describe().
    /// @param paint Paints it.
    /// @return The control (a static: InvalidateRect it to repaint).
    HWND block(int height, const std::wstring& name, std::function<void(HDC, const RECT&, const Palette&)> paint);
    /// A full-width drawn area as a row of the current group, in its card (a curve), as block() draws one.
    /// @param height Its height at 100 %.
    /// @param name Its name, for screen readers and describe(); change it with SetWindowTextW.
    /// @param paint Paints it, the card's color too.
    /// @param row Gets its row, to hide it with show_row(); nullptr if not needed.
    /// @return The control (a static: InvalidateRect it to repaint).
    HWND block_row(int height, const std::wstring& name, std::function<void(HDC, const RECT&, const Palette&)> paint,
                   RowId* row = nullptr);
    /// Cards side by side, one picked (the Subtitles page's styles): each a drawn sample above its name. A group of
    /// its own, with no card drawn around them. They're radio buttons, so arrow keys move between them and screen
    /// readers read them as a set. Equal widths, wrapping to more lines when the page is narrow.
    /// @param heading The group's heading, or "".
    /// @param names The cards' names.
    /// @param selected The picked one's place, or -1.
    /// @param paint Paints card i's sample.
    /// @param chosen Called with the card the user picked.
    /// @return The cards, in order (pick one from code with set_radio()).
    std::vector<HWND> add_cards(const std::wstring& heading, const std::vector<std::wstring>& names, int selected,
                                std::function<void(int, HDC, const RECT&, const Palette&)> paint,
                                std::function<void(int)> chosen);
    /// Shows or hides one of add_cards()' cards (a choice offered only sometimes); the others close up. The picked
    /// card isn't hidden: pick another first (set_radio()).
    /// @param card The card.
    /// @param shown True to show it.
    void show_card(HWND card, bool shown);

private:
    /// A control on a row.
    struct Control {
        HWND wnd = nullptr;        ///< the window
        int width = 0;             ///< its width at the current scaling
        std::string kind;          ///< toggle, dropdown, slider, edit, number, text, path, button, accent, drawn, fold
        HWND value = nullptr;      ///< a slider's value text
        bool greyed = false;       ///< set_greyed(): it does nothing now
        HWND button = nullptr;     ///< key chips: their Change… button, Cancel while capturing
        bool external = false;     ///< a link or button that opens outside the app
        bool open = false;         ///< an expander is open
        int lines = 1;             ///< a text box's lines; more than 1: across the card, under the label
        std::wstring placeholder;  ///< a multi-line text box's grey text while empty (painted: Windows has none)
        std::function<void(bool)> toggled;                            ///< a toggle's callback
        std::function<void(int)> picked;                              ///< a drop-down's or a slider's callback
        std::function<void(const std::wstring&)> typed;               ///< an edit's callback
        std::function<void()> leave;                                  ///< an edit's callback when it loses the focus
        std::function<void(const std::string&)> keyed;                ///< key chips' callback
        std::string keys;                                             ///< key chips: the keys, "" for none
        bool capturing = false;                                       ///< key chips are taking keys
        std::function<void()> clicked;                                ///< a button's callback
        std::function<std::wstring(int)> text;                        ///< a slider's value text
        std::function<void(HDC, const RECT&, const Palette&)> paint;  ///< a drawn area
        int shown_w = 0;       ///< its width as laid out: a drop-down or a path gives way to a long label
        RECT box{};            ///< edits: the field drawn around them, in page coordinates without scrolling
        int height = 0;        ///< a block's height at the current scaling
        bool hidden = false;   ///< a card left out (show_card())
        bool hot = false;      ///< a drop-down: the mouse is over it
        int picked_at = -1;    ///< a drop-down: its pick when the list opened (the accent bar's item)
        bool dropped = false;  ///< a drop-down: its list is open, so a change is only the highlight's
        bool escaped = false;  ///< a drop-down: Esc closes its list, the old pick stays
        bool settled = false;  ///< a drop-down: picked as its list closed; a CBN_SELCHANGE may still follow
        bool left = false;     ///< at the row's left (to_left())
    };
    /// A row.
    struct Row {
        int group = 0;                  ///< its group's place
        int parent = -1;                ///< the row it's nested under, or -1
        std::string id;                 ///< what set_id() gave it, or ""
        HWND label = nullptr;           ///< its label
        HWND description = nullptr;     ///< its description, or nullptr
        HWND icon = nullptr;            ///< its icon before the label, or nullptr
        std::vector<Control> controls;  ///< left to right
        bool shown = true;              ///< laid out (its group and parent are shown)
        bool hidden = false;            ///< left out by show_row()
        RECT rect{};                    ///< where it is, in page coordinates without scrolling
    };
    /// A group.
    struct Group {
        std::wstring heading;   ///< its heading, or ""
        bool advanced = false;  ///< shown only with the advanced settings
        bool bare = false;      ///< no card drawn: a block, cards, or a group(..., bare) (a dialog's buttons)
        RECT card{};            ///< its card, in page coordinates without scrolling; empty when hidden
        RECT heading_rect{};    ///< its heading
    };

    /// The page's procedure; forwards to handle().
    /// @wndproc
    static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    /// The page's messages.
    /// @winmsg
    LRESULT handle(UINT msg, WPARAM wp, LPARAM lp);
    /// The key chips' procedure: paints them and, while capturing, takes the keys.
    /// @wndproc
    static LRESULT CALLBACK keys_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    /// The drop-downs' subclass: paints the box itself and tracks the mouse over it.
    /// @param hwnd The combo box.
    /// @param msg The message.
    /// @param wp Its wParam.
    /// @param lp Its lParam.
    /// @param id The subclass's id.
    /// @param self The page.
    /// @return The message's result.
    static LRESULT CALLBACK dropdown_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR self);
    /// A drop-down's pick, not the highlight in its open list.
    /// @param c The drop-down.
    /// @return The item's place, or -1.
    static int picked_item(const Control& c);
    /// Paints a drop-down's box: field, edges, the pick's text, the chevron, the focus ring.
    /// @param c The drop-down.
    /// @param dc Where.
    void paint_dropdown(const Control& c, HDC dc);
    /// Draws one item of a drop-down's open list (WM_DRAWITEM).
    /// @param d The item.
    void draw_dropdown_item(const DRAWITEMSTRUCT& d);
    /// Paints key chips.
    /// @param c The chips.
    /// @param dc Where.
    void paint_keys(const Control& c, HDC dc);
    /// Has the whole page drawn again, its controls too: one commit (commit_all()) at the next WM_PAINT.
    void redraw_all();
    /// The row a link control is on, if it is one, for its focus ring around the whole row.
    /// @param control The control.
    /// @return The row, or nullptr.
    const Row* link_row(HWND control) const;
    /// Where a row's focus ring goes: around the row, in the page's client coordinates.
    /// @param r The row.
    /// @return The rectangle.
    RECT ring_rect(const Row& r) const;
    /// Draws the page and every control on it in memory and commits them together, so no half-drawn page shows.
    void commit_all();
    /// Paints the background, the info bar, the headings and the cards.
    /// @param dc Where.
    void paint(HDC dc);
    /// Whether a control is a text box: drawn as a field, the borderless edit centered in it.
    /// @param c The control.
    /// @return True for one.
    static bool boxed(const Control& c) { return c.kind == "edit" || c.kind == "number" || c.kind == "area"; }
    /// A multi-line text box's procedure: paints its placeholder while it's empty.
    /// @subclassproc
    static LRESULT CALLBACK area_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR ref);
    /// A label's, button's or slider's procedure: it draws in memory and commits once, and the mouse wheel over it
    /// scrolls the page, it doesn't move a slider.
    /// @subclassproc
    static LRESULT CALLBACK control_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR ref);
    /// Draws a toggle (custom draw).
    /// @param draw The control's custom draw.
    /// @return What custom draw returns.
    LRESULT draw_toggle(NMCUSTOMDRAW& draw);
    /// Draws a slider's channel and thumb (custom draw).
    /// @param draw The control's custom draw.
    /// @return What custom draw returns.
    LRESULT draw_slider(NMCUSTOMDRAW& draw);
    /// Draws a radio button as a circle (custom draw).
    /// @param draw The control's custom draw.
    /// @return What custom draw returns.
    LRESULT draw_radio(NMCUSTOMDRAW& draw);
    /// Draws one of add_cards()' cards (custom draw): its sample, its name, an accent border when picked.
    /// @param draw The control's custom draw.
    /// @param c The card.
    /// @return What custom draw returns.
    LRESULT draw_card(NMCUSTOMDRAW& draw, const Control& c);
    /// Lays out a block's or cards' row, which have no label column.
    /// @param r The row.
    /// @param width The page's width for rows.
    /// @return Its height.
    int special_height(const Row& r, int width) const;
    /// Draws a button (accent or plain) or a link's chevron (custom draw).
    /// @param draw The control's custom draw.
    /// @param c The control.
    /// @return What custom draw returns.
    LRESULT draw_button(NMCUSTOMDRAW& draw, const Control& c);
    /// Finds a control.
    /// @param wnd Its window.
    /// @return It, or nullptr.
    Control* find(HWND wnd);
    /// Adds a control to a row.
    /// @param row The row.
    /// @param c The control.
    /// @return Its window.
    HWND add(RowId row, Control c);
    /// Makes a child control in the page's font.
    /// @param cls Its class.
    /// @param text Its text.
    /// @param style Its style, besides WS_CHILD.
    /// @param ex Its extended style.
    /// @return It.
    HWND make(const wchar_t* cls, const std::wstring& text, DWORD style, DWORD ex = 0);
    /// Whether a row and the rows it's nested under are shown (their toggles on, their groups shown).
    /// @param r The row.
    /// @return True if shown.
    bool row_shown(const Row& r) const;

    HINSTANCE inst_;                         ///< the app
    const Fonts& fonts_;                     ///< the shell's fonts
    Palette palette_;                        ///< the colors
    HWND wnd_ = nullptr;                     ///< the page
    HBRUSH bg_ = nullptr;                    ///< palette_.bg
    HWND intro_ = nullptr;                   ///< the paragraph from intro(), or nullptr
    int intro_h_ = 0;                        ///< its height as laid out
    HBRUSH surface_ = nullptr;               ///< palette_.surface: cards
    HBRUSH field_ = nullptr;                 ///< palette_.field: inputs
    HFONT chevron_ = nullptr;                ///< the drop-downs' arrow: the icon font at 12 px
    HWND tooltip_ = nullptr;                 ///< tooltips of shortened paths
    std::vector<Group> groups_;              ///< the groups, top to bottom
    std::vector<Row> rows_;                  ///< the rows, top to bottom
    HWND advanced_toggle_ = nullptr;         ///< "Show advanced settings", or nullptr
    std::function<void(bool)> on_advanced_;  ///< called after it's flipped
    bool advanced_ = false;                  ///< the advanced settings are shown
    /// The info bar's ground: tinted by its kind.
    /// @return Its color.
    COLORREF info_fill() const;
    /// The width the info bar's buttons take at its right, gaps included: its text wraps before them.
    /// @return It, in pixels.
    int info_buttons_w() const {
        return (info_action_.clicked ? info_action_.width + px(8) : 0) +
               (info_close_.clicked ? info_close_.width + px(8) : 0);
    }
    Info info_ = Info::None;           ///< the info bar's kind
    std::wstring info_text_;           ///< its text
    std::wstring info_title_;          ///< its bold first line, or ""
    RECT info_rect_{};                 ///< where it is
    std::wstring footnote_;            ///< footnote(), or ""
    RECT footnote_rect_{};             ///< where it is
    Control info_action_;              ///< its button (wnd nullptr until there's one)
    Control info_close_;               ///< its ✕ (kind "close")
    Control info_fold_;                ///< its "Details" under the text (kind "fold"), shown while there are details
    std::wstring info_details_;        ///< the technical reason the fold shows, or ""
    HWND info_title_wnd_ = nullptr;    ///< the bar's title, a static text: screen readers read it (Ben)
    HWND info_line_wnd_ = nullptr;     ///< its text
    HWND info_details_wnd_ = nullptr;  ///< its details, while the fold is open
    HBRUSH info_brush_ = nullptr;      ///< the bar's ground, behind those texts
    COLORREF info_brush_color_ = 0;    ///< its color
    bool info_open_ = false;           ///< the fold is open
    RECT info_details_rect_{};         ///< where the details are, while open
    RECT info_title_rect_{};           ///< where its title is
    RECT info_line_rect_{};            ///< where its text is
    int scroll_ = 0;                   ///< pixels scrolled down
    bool moving_ = false;              ///< arrange() is moving the controls
    bool redraw_all_ = true;           ///< the next WM_PAINT commits the whole page, not only what's invalid
    int flash_ = -1;                   ///< the row reveal() outlines for a moment, or -1
    int height_ = 0;                   ///< the content's height
};

/// @}

}  // namespace rty::app
