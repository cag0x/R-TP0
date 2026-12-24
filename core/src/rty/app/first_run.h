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
#include "rty/core/capture_worker.h"
#include "rty/core/gpu.h"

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

/// A speech model the Model step offers.
struct FirstRunModel {
    std::string id;               ///< the Input page's Model choice for it
    std::wstring card;            ///< "Balanced"
    std::wstring description;     ///< "Good for most games and videos"
    uint64_t download_bytes = 0;  ///< its download
    uint64_t vram_bytes = 0;      ///< the graphics memory it needs while transcribing
    bool on_disk = false;         ///< downloaded already
    bool recommended = false;     ///< the engine's pick when unsure
};

/// The model download: the one running, or how the last one ended.
struct Download {
    /// How far it is.
    enum class Phase {
        Idle,       ///< none since the app's start
        Running,    ///< under way
        Done,       ///< in, and verified
        Cancelled,  ///< stopped by the user
        Failed,     ///< ended with an error
    };
    Phase phase = Phase::Idle;    ///< how far it is
    std::string model;            ///< its catalog name
    uint64_t got = 0;             ///< bytes so far
    uint64_t total = 0;           ///< its size; 0: not known, or it's only starting
    double bytes_per_second = 0;  ///< its rate; 0: not measured yet
    std::string error;            ///< Failed: what went wrong, in English; IPC answers it too
    /// Whether it runs.
    /// @return True if so.
    bool running() const { return phase == Phase::Running; }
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
    std::function<std::wstring()> default_output;          ///< the name of Windows' default output now; "" if unknown
    std::function<std::vector<FirstRunModel>()> models;    ///< the Model step's cards, smallest first
    std::function<std::optional<Gpu>()> gpu;               ///< the graphics card, for the advice; none: the processor
    std::function<std::string()> model;                    ///< the Model choice now (a FirstRunModel id)
    std::function<void(const std::string& id)> set_model;  ///< sets it, as the Input page does
    std::function<bool(const std::string& id)> download;   ///< sets it and starts its download; false if one runs
    std::function<Download()> download_state;              ///< the download now
    std::function<void()> cancel_download;  ///< Cancel: stops it (closing the window doesn't)  ///< the name of
                                            ///< Windows' default output now; "" if unknown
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
    /// Closes the Sound step's devices, for quitting: they close on threads of their own (CaptureWorker::all_idle()).
    void stop_meters();
    /// Gives the window its keyboard messages (Tab, Enter, Esc); call from the message loop.
    /// @param msg The message.
    /// @return True if it took it.
    bool translate(MSG& msg);
    /// IPC `firstrun`.
    /// @param arg "" or `state`, `show`, `next`, `back`, `skip`, `pick <n>` (the step's n-th card, from 1),
    ///        `choose <key> <value>` (a drop-down of the step), `cancel` (the Model step's download).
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
    /// Builds the Model step: the advice for this PC, a card per model with its size, and the download's progress
    /// and Cancel while one runs.
    void build_model();
    /// Next on the Model step: picks the model; one not on disk starts downloading and the step stays, showing it.
    /// @return True to go on to the next step.
    bool next_from_model();
    /// Names the Model step's accent button: Download for a picked model not on disk, else Next.
    void name_next();
    /// Follows the download on the Model step and Try it (twice a second): the progress, and the step again when it
    /// starts or ends.
    void follow_download();
    /// The model card picked, the advice's pick, or one on disk.
    /// @param models The cards.
    /// @param advice Gets the info bar's text.
    /// @param recommended Gets the advice's pick: the card called Recommended.
    /// @return The card's place.
    size_t advise(const std::vector<FirstRunModel>& models, std::wstring& advice, size_t& recommended) const;
    /// Builds the Setups step: a card per ready-made setup (setups.h), then Something else; picking one applies it.
    void build_setup();
    /// Builds the Languages step: the engine's language drop-downs.
    void build_languages();
    /// Builds the Sound step: a card per source with its level, the outputs metered at once, a microphone once
    /// picked.
    void build_sound();
    /// Starts metering a card's source.
    /// @param i The card's place.
    void meter(size_t i);
    /// Adds a card's level bar: the source's loudness now.
    /// @param row The card's row.
    /// @param level Its level, 0..1, read when the bar is drawn.
    /// @return The bar's control.
    HWND add_level(Page::RowId row, const float* level);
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
    Page::RowId ready_row_ = -1;  ///< Try it's Ready row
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
        FirstRunSource source;                          ///< what it meters
        std::unique_ptr<audio::CaptureWorker> capture;  ///< records while the step shows (a microphone once picked)
        std::atomic<float> peak{0};                     ///< the loudest sample since the last draw
        bool failed = false;                            ///< its microphone can't be opened (as last shown)
        float shown = 0;                                ///< the bar, 0..1, falling slowly
        HWND bar = nullptr;                             ///< the drawn side of its card
        Page::RowId row = -1;                           ///< its card
    };
    std::vector<std::unique_ptr<Meter>> meters_;              ///< the Sound step's, one per card
    std::vector<std::pair<FirstRunChoice, HWND>> dropdowns_;  ///< the Languages step's, with their controls
    std::vector<FirstRunModel> models_;                       ///< the Model step's cards
    std::string setup_pick_;         ///< the setup card picked ("other": Something else), kept across steps
    std::string model_pick_;         ///< the model card picked, kept while the step is rebuilt
    Download download_seen_;         ///< the download state the step shows
    Page::RowId download_row_ = -1;  ///< the download's row, or -1
    HWND download_bar_ = nullptr;    ///< its progress bar
    float download_done_ = 0;        ///< its fraction, 0..1
    int ticks_ = 0;                  ///< METER_TIMER's ticks, for the once-a-second updates

    /// A Sound card's description: what the source is, Windows' default output now for Sound on this PC, and
    /// "Listening… say something" while a microphone is open.
    /// @param m The card's meter.
    /// @return The text.
    std::wstring about(const Meter& m) const;
};

/// @}

}  // namespace rty::app
