#pragma once
/// @file
/// The first run (issue #81, SPEC section 1): "Set up R-TP0", a window of six skippable steps (Welcome, What do you
/// want to do, Sound, Languages, Speech model, Try it) shown at the first start and again from About and help.
/// @ingroup app
#include <windows.h>
#include <atomic>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "rty/app/controls.h"
#include "rty/app/shell.h"
#include "rty/core/audio_capture.h"

namespace rty::app {

/// @addtogroup app
/// @{

/// A sound source the Sound step offers: the default output, an output (recorded as loopback) or a microphone.
struct FirstRunSource {
    std::string id;                       ///< what the Input page's Listen to calls it
    std::wstring label;                   ///< what the card says: "Sound on this PC", the device's name
    bool microphone = false;              ///< opened only once picked (a headset's mic switches it to call mode)
    bool recommended = false;             ///< the default output: "Recommended"
    std::optional<audio::Device> device;  ///< none: the default output
};

/// A choice the Languages step offers: one of the engine's language settings, as a drop-down.
struct FirstRunChoice {
    std::string key;                   ///< the engine's setting
    std::wstring label;                ///< "People speak"
    std::wstring description;          ///< the engine's words for it
    std::vector<std::string> values;   ///< what can be picked
    std::vector<std::wstring> labels;  ///< how each one reads
    std::string value;                 ///< the value now
};

/// What the first run asks the app and tells it. The app fills these in; the window keeps no settings itself.
struct FirstRunHooks {
    std::function<std::wstring()> summary;                 ///< Try it's line: "Sound on this PC · ... · Balanced model"
    std::function<std::vector<FirstRunSource>()> sources;  ///< the Sound step's cards, the default output first
    std::function<std::string()> source;                   ///< the source picked now (a FirstRunSource id)
    std::function<void(const std::string& id)> set_source;  ///< picks one, as the Input page does
    /// The Languages step's drop-downs: the engine's language settings; none leaves the step out.
    std::function<std::vector<FirstRunChoice>()> languages;
    std::function<void(const std::string& key, const std::string& value)> set_language;  ///< sets one, as its page does
    std::function<std::wstring()> default_output;  ///< the name of Windows' default output now; "" if unknown
    /// Welcome's picture: the subtitle as it will look, over a scene (the Subtitles page's preview); the caller
    /// frees it. nullptr for none.
    std::function<HBITMAP(int width, int height)> scene;
    std::function<bool()> listening;           ///< whether R-TP0 is listening now
    std::function<void()> toggle_listening;    ///< Try it's Start and Stop
    std::function<std::string()> listen_keys;  ///< the listen shortcut as settings keep it, "Ctrl+Alt+L"; "" for none
    /// The window closed: finished (Finish) or skipped (Skip setup, ×). Either way the first run is done.
    std::function<void(bool skipped)> done;
};

/// The first run's window. One for the app's life: show() starts it again at Welcome.
class FirstRun {
public:
    /// The steps, numbered as the progress strip counts them.
    enum Step {
        WELCOME = 1,  ///< what R-TP0 does
        SETUP,        ///< what do you want to do: a ready-made setup
        SOUND,        ///< where the voices come from
        LANGUAGES,    ///< which languages
        MODEL,        ///< download the speech model
        TRY,          ///< try it
    };

    /// Makes the window, hidden.
    /// @param inst The app.
    /// @param fonts The shell's fonts; must outlive the window.
    /// @param palette The colors.
    /// @param hooks What it asks the app and tells it.
    FirstRun(HINSTANCE inst, const Fonts& fonts, const Palette& palette, FirstRunHooks hooks);
    /// Destroys the window.
    ~FirstRun();
    FirstRun(const FirstRun&) = delete;
    FirstRun& operator=(const FirstRun&) = delete;

    /// Shows the window at Welcome.
    void show();
    /// Whether the window is shown.
    /// @return True if it is.
    bool visible() const { return IsWindowVisible(wnd_) != FALSE; }
    /// The window.
    /// @return It.
    HWND hwnd() const { return wnd_; }
    /// Follows a theme change.
    /// @param palette The new colors.
    void set_palette(const Palette& palette);
    /// Updates Try it's Start or Stop after listening started or stopped.
    void listening_changed();
    /// Gives the window its keyboard messages (Tab, Enter, Esc); call from the message loop.
    /// @param msg The message.
    /// @return True if it took it.
    bool translate(MSG& msg);
    /// IPC `firstrun`.
    /// @param arg "" or `state`, `show`, `next`, `back`, `skip`, `pick <n>` (the step's n-th card, from 1),
    ///        `choose <key> <value>` (a drop-down of the step).
    /// @return The reply: the state after it, `ok visible=<0|1> step=<n>/6 title=<title> | buttons=<...> | <rows>`,
    ///         with ` | summary=<...>` on Try it, ` | picked=<n>` on a step of cards, ` | meters=<n running>` on
    ///         Sound.
    std::string command(const std::string& arg);

private:
    /// The window's procedure; forwards to handle().
    /// @wndproc
    static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    /// The window's messages.
    /// @winmsg
    LRESULT handle(UINT msg, WPARAM wp, LPARAM lp);
    /// Goes to a step: its title, text and controls, the buttons' words.
    /// @param step The step.
    void go(Step step);
    /// The step after or before the current one, among the steps there are.
    /// @param ahead After (true) or before.
    /// @return It, or the current one at either end.
    Step neighbour(bool ahead) const;
    /// Closes the window and tells the app.
    /// @param skipped Skipped (Skip setup, ×) rather than finished.
    void close(bool skipped);
    /// Builds Try it's controls.
    void build_try();
    /// Builds the Languages step: the engine's language drop-downs.
    void build_languages();
    /// Builds the Sound step: a card per source with its level, the outputs metered at once, a microphone once
    /// picked.
    void build_sound();
    /// Starts metering a card's source.
    /// @param i The card's place.
    void meter(size_t i);
    /// Adds the right side of a card: a pill ("Recommended", a size) and, for a meter, the level bar.
    /// @param row The card's row.
    /// @param pill The pill's text; "" for none.
    /// @param level The level to draw (0..1), or nullptr for no bar.
    /// @return The drawn control (InvalidateRect it to redraw the bar).
    HWND add_side(Page::RowId row, const std::wstring& pill, const float* level);
    /// Adds a card to the step's set.
    /// @param row Its row.
    /// @param selected It's the one picked.
    /// @param chosen Called when it's picked.
    void add_card(Page::RowId row, bool selected, std::function<void()> chosen);
    /// Places the page and the buttons for the window's size.
    void layout();
    /// Paints the progress strip, the title, the text, Welcome's picture and the footer.
    /// @param dc Where.
    void paint(HDC dc);
    /// Paints Welcome's picture: the subtitle over a scene.
    /// @param dc Where.
    /// @param r Its place.
    void paint_welcome(HDC dc, const RECT& r);
    /// Draws a footer button (owner-drawn): Skip setup as a link, Back plain, Next in the accent color.
    /// @param d The button.
    void draw_button(const DRAWITEMSTRUCT& d);
    /// The body's place: under the text, over the footer.
    /// @return It, in client coordinates.
    RECT body() const;

    HINSTANCE inst_;              ///< the app
    const Fonts& fonts_;          ///< the shell's fonts
    Palette palette_;             ///< the colors
    FirstRunHooks hooks_;         ///< what it asks the app and tells it
    HWND wnd_ = nullptr;          ///< the window
    HWND skip_ = nullptr;         ///< "Skip setup"
    HWND back_ = nullptr;         ///< "Back"
    HWND next_ = nullptr;         ///< "Next", "Get started" or "Finish"
    std::vector<Step> steps_;     ///< the steps there are, in order
    Step step_ = WELCOME;         ///< the step shown
    std::unique_ptr<Page> page_;  ///< the step's controls; none on Welcome
    HWND start_ = nullptr;        ///< Try it's Start or Stop
    std::wstring title_;          ///< the step's title
    std::wstring text_;           ///< the text under it
    std::wstring after_;          ///< Welcome's text under the picture
    bool keyboard_ = false;       ///< a key was pressed since show(): focus rings are drawn
    /// A card of a step's set.
    struct Card {
        HWND radio = nullptr;          ///< its radio button
        std::function<void()> chosen;  ///< what picking it does
    };
    std::vector<Card> cards_;  ///< the step's cards, top to bottom
    int picked_ = -1;          ///< the card picked, or -1
    /// A source's level, measured on its capture's thread and drawn on ours.
    struct Meter {
        FirstRunSource source;                    ///< what it meters
        std::unique_ptr<audio::Capture> capture;  ///< running while the step shows (a microphone once picked)
        std::atomic<float> peak{0};               ///< the loudest sample since the last draw
        float shown = 0;                          ///< the bar, 0..1, falling slowly
        HWND bar = nullptr;                       ///< the drawn side of its card
        Page::RowId row = -1;                     ///< its card
    };
    std::vector<std::unique_ptr<Meter>> meters_;              ///< the Sound step's, one per card
    std::vector<std::pair<FirstRunChoice, HWND>> dropdowns_;  ///< the Languages step's, with their controls
    int ticks_ = 0;                                           ///< METER_TIMER's ticks, for the once-a-second updates

    /// A Sound card's description: what the source is, Windows' default output now for Sound on this PC, and
    /// "Listening… say something" while a microphone is open.
    /// @param m The card's meter.
    /// @return The text.
    std::wstring about(const Meter& m) const;
};

/// @}

}  // namespace rty::app
