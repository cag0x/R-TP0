/// @file
/// The app: the subtitle window, the Input and Shortcuts pages, IPC commands, settings, and wWinMain.
/// @ingroup app
#include "rty/core/anchors.h"
#include "rty/core/color.h"
#include "rty/app/commands.h"
#include "rty/app/debug_window.h"
#include "rty/app/settings_window.h"
#include "rty/app/page_ids.h"
#include "rty/app/report.h"
#include "rty/app/report_window.h"
#include "rty/app/tray.h"
#include "rty/app/tray_status.h"
#include "rty/app/app_icon.h"
#include "rty/app/shell.h"
#include "rty/app/ipc.h"
#include "rty/app/ipc_results.h"
#include "rty/core/logging.h"
#include "rty/core/place.h"
#include "rty/core/render.h"
#include "rty/app/crash.h"
#include "rty/app/pipeline.h"
#include "rty/pipeline/listening.h"
#include "rty/pipeline/offline.h"
#include "rty/core/hotkey.h"
#include "rty/core/lang.h"
#include "rty/core/presets.h"
#include "rty/core/settings.h"
#include "rty/plugins/fields.h"
#include "rty/core/audio_play.h"
#include "rty/app/first_run.h"
#include "rty/app/screenshot.h"
#include "rty/app/overlay.h"
#include "rty/app/pill.h"
#include "rty/app/setups.h"
#include "rty/app/warnings.h"
#include "rty/core/audio_capture.h"
#include "rty/core/device_watch.h"
#include "rty/core/audio_file.h"
#include "rty/core/cfar.h"
#include <mutex>
#include <cmath>
#include "rty/outputs/on_screen.h"
#include "rty/outputs/router.h"
#include "rty/plugins/loader.h"
#include "rty/plugins/catalog.h"
#include "rty/core/gpu.h"
#include <nlohmann/json.hpp>
#include "rty/core/utf8.h"
#include "rty/core/download.h"
#include <algorithm>
#include <cwctype>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <map>
#include <optional>
#include <sstream>
#include <thread>
#include <shellapi.h>
#include <dwmapi.h>
#include <windowsx.h>  // GET_X_LPARAM
#include <objidl.h>    // gdiplus.h needs IStream, which WIN32_LEAN_AND_MEAN leaves out
#include <gdiplus.h>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <string>

static const UINT_PTR QUIT_TIMER = 1;       ///< IPC `quit`: closes the window once the reply is sent
static const UINT_PTR ROW_HOVER_TIMER = 3;  ///< shows the buttons once the mouse has rested on the subtitle
static const UINT ROW_HOVER_MS = 500;       ///< how long it rests first
static const UINT_PTR ROW_FADE_TIMER = 4;   ///< steps the buttons' fades
static const UINT ROW_FADE_MS = 15;         ///< one step
/// Polls the cursor: the subtitle and its buttons are click-through, so they get no mouse messages to hover by.
static const UINT_PTR POINTER_TIMER = 5;
static const UINT POINTER_MS = 50;            ///< how often
static const UINT_PTR MOVE_IDLE_TIMER = 6;    ///< move mode left untouched this long cancels (greta)
static const UINT MOVE_IDLE_MS = 30000;       ///< how long
static const int MOVE_ESC_HOTKEY = 0xB001;    ///< Esc in move mode: the subtitle never has the keys, so a hotkey
static const int MOVE_ENTER_HOTKEY = 0xB002;  ///< Enter in move mode
/// The buttons on the subtitle (#54, "Buttons on the subtitle"), left to right; the eye sits in the corner.
enum {
    BUTTON_MOVE,      ///< starts move mode
    BUTTON_SETTINGS,  ///< opens the settings window
    BUTTON_EYE,       ///< hides or shows the subtitles
    BUTTON_COUNT      ///< how many
};
static const char* const BUTTON_NAMES[] = {"move", "settings", "eye"};  ///< their IPC names
static rty::app::Overlay g_row;               ///< the buttons, over the subtitle's top-right corner
static HWND g_row_tip = nullptr;              ///< their tooltips
static bool g_row_up = false;                 ///< the mouse rested ROW_HOVER_MS: the row shows
static float g_row_alpha = 0;                 ///< the row's fade, 0..1
static float g_hot_alpha[BUTTON_COUNT] = {};  ///< each button's fade to full
static int g_hot = -1;                        ///< the button under the cursor, while the row shows
static int g_hot_ipc = -1;                    ///< IPC `subtitle hover <button>`: the button it's on
static int g_pressed = -1;                    ///< pressed on this button, shown in full; a release on it clicks
/// The subtitle in edit mode, when it has no text.
static const wchar_t* const EDIT_HINT = L"Drag to move the subtitle, drag its sides to change its width";
static const int MIN_WIDTH = 200;      ///< the subtitle's narrowest, in pixels at 100 % (scaled with px())
static const int DEFAULT_HEIGHT = 80;  ///< the subtitle's height before its first text, at 100 % (px())
static const int SNAP_REACH = 8;       ///< pixels a dragged subtitle snaps from, at 100 % (its monitor's scaling)
static POINT g_grab{};                 ///< a move's grab: the cursor minus the window's top left (WM_ENTERSIZEMOVE)
/// Move mode (the Subtitles page's Move, the tray's "Move subtitles"): the subtitle can be moved and resized, with a
/// dashed frame and Done and Reset under it, until Done, Enter or Esc.
/// @return True in move mode.
static bool editing();
static bool g_moving = false;         ///< in move mode
static bool g_move_keys = false;      ///< move mode holds Esc and Enter (no other app had them)
static RECT g_move_from{};            ///< where the subtitle was when move mode began: Esc puts it back
static rty::app::Overlay g_move_bar;  ///< Done and Reset under the subtitle in move mode
static RECT g_bar_done{};             ///< the bar's Done, in its pixels
static RECT g_bar_reset{};            ///< its Reset
/// Draws the move bar and puts it under the subtitle; hides it out of move mode.
/// @param hwnd The subtitle window.
static void place_move_bar(HWND hwnd);
/// Draws the buttons at their fades and puts them on the subtitle's corner; hides them when they're gone.
/// @param hwnd The subtitle window.
static void draw_row(HWND hwnd);
static bool g_hover = false;      ///< the mouse is over the subtitle
static bool g_hover_ipc = false;  ///< IPC `subtitle hover`: over it until `subtitle leave`, whatever the cursor does
static std::wstring g_text;       ///< the subtitle's text; none: nothing drawn
static size_t g_settled = 0;      ///< how many of its characters can't change any more; the rest is drawn paler
static const rty::logging::Logger g_log("App");          ///< the app's logger
static rty::render::Style g_style;                       ///< the subtitle's look, from [style]
static rty::app::SettingsWindow* g_window = nullptr;     ///< the settings window; lives all of wWinMain
static rty::app::DebugWindow* g_debug_window = nullptr;  ///< the debug window, only with --debug
static rty::app::Tray* g_tray = nullptr;                 ///< the tray icon; lives all of the message loop
static rty::app::ReportWindow* g_report = nullptr;       ///< Report a problem's window; lives all of the message loop
static rty::app::commands::Dispatcher g_commands;        ///< every command, by name (#281)
static rty::app::FirstRun* g_first_run = nullptr;        ///< the first run's window; lives all of the message loop
static const UINT WM_TRAY_MENU = WM_APP + 31;            ///< IPC `tray-menu open`: opens the menu, not inside the call
static rty::render::Image g_image;                       ///< what the subtitle window shows now
static rty::plugins::Loader* g_plugins = nullptr;        ///< the loaded plugins; lives all of wWinMain
/// One instance of every loaded plugin for the app's lifetime, so their settings pages stay up.
static std::vector<rty::plugins::Instance<rty::models::Engine>> g_engines;
static std::vector<rty::plugins::Instance<rty::outputs::Output>> g_outputs;  ///< the plugins' outputs
/// The plugins' speech detectors. The voice model (silero) decides what is speech while "Find speech by" says so
/// (#173); other detectors aren't in the live chain yet (choosing them is #66).
static std::vector<rty::plugins::Instance<rty::audio::Detector>> g_detectors;
/// The voice model's detector, if its plugin is loaded.
/// @return It, or nullptr.
static rty::audio::Detector* voice_detector() {
    for (auto& d : g_detectors)
        if (d.host->name() == "silero") return d.object.get();
    return nullptr;
}
/// The plugins' denoisers; not in the live chain yet (choosing them is #66).
static std::vector<rty::plugins::Instance<rty::audio::Denoiser>> g_denoisers;
static rty::outputs::Router* g_router = nullptr;             ///< sends results to every output that's on
static rty::app::Pipeline* g_pipeline = nullptr;             ///< listening, when it runs
static rty::outputs::OnScreenOutput* g_on_screen = nullptr;  ///< the subtitle, as an output
static const UINT_PTR LINGER_TIMER = 40;                     ///< drives the subtitle's linger time-out
static const UINT WM_DEVICES = WM_APP + 18;                  ///< g_device_watch has a new device list
static const UINT WM_PIPELINE_RESULT = WM_APP + 10;          ///< lParam: a models::Result* for the outputs
static const UINT WM_INPUT_APPLY = WM_APP + 11;  ///< the Input page changed: start, stop or restart listening

/// The Input page: what to listen to, with which engine and model, and whether to listen now.
struct InputChoice {
    std::string source;   ///< the Listen to choice's label
    std::string engine;   ///< the engine plugin's name
    std::string model;    ///< the Model choice's label
    bool listen = false;  ///< the Listening checkbox
    /// Whether two choices are the same.
    /// @param o The other one.
    /// @return True if every field matches.
    bool operator==(const InputChoice& o) const {
        return source == o.source && engine == o.engine && model == o.model && listen == o.listen;
    }
};
static InputChoice g_input;                         ///< the Input page as it is
static InputChoice g_input_applied;                 ///< what the pipeline was last brought in line with
static rty::settings::Store* g_settings = nullptr;  ///< settings.ini; lives all of wWinMain
static std::string g_loaded_model;                  ///< load_key() of the last load, so a restart doesn't reload it
static std::map<std::string, std::string> g_engine_device;  ///< engine -> its "device" field, for engines with one
static std::string g_default_output;  ///< the name of Windows' default output now (refresh_devices())
static rty::audio::DeviceWatch* g_device_watch = nullptr;  ///< lists the devices; lives while the plugins do
static std::vector<std::pair<std::string, rty::audio::Device>> g_sources;    ///< source_id() -> device
static std::vector<std::pair<std::string, std::wstring>> g_models;           ///< choice label -> model file
static const char* const DEFAULT_SOURCE = "Default output (what you hear)";  ///< the default Listen to choice (saved)
static const char* const DEFAULT_SOURCE_LABEL = "Sound on this PC (what you hear)";  ///< what it shows (#79)
static const char* const NO_MODEL = "(no model files found)";  ///< the Model choice when there's none
/// The engines' catalog models not on disk: choice label -> where to get one and where it goes.
struct CatalogModel {
    std::string label;   ///< the Model choice's label
    std::string name;    ///< the model's name in the engine's catalog
    std::string url;     ///< where to download it
    std::string sha256;  ///< its hash, checked after the download
    std::wstring path;   ///< `<g_models_dir>\<file>`
};
static std::vector<CatalogModel> g_catalog;     ///< the models on offer, not on disk
static std::vector<std::wstring> g_model_dirs;  ///< where models are looked for (input_page), in order
static std::wstring g_models_dir;               ///< downloads go here: `%LOCALAPPDATA%\R-TP0\models`, or --models-dir
static std::string g_catalog_url;               ///< --catalog-url (tests): every download comes from here instead
static const UINT WM_FETCH_DONE = WM_APP + 13;  ///< lParam: a std::string*, why the download failed (empty: it's in)
static std::thread g_fetch;                     ///< the model download, one at a time
static std::atomic<bool> g_fetch_stop{false};   ///< asks the download to stop (cancelled, or the app is closing)
static std::string g_fetching;                  ///< the catalog name of the model downloading, while g_fetch runs
/// Removes the unfinished downloads of the models on offer: they take up to several GB, and nothing shows them.
/// @param unused_for Only those nobody went on with for this long.
static void discard_downloads(std::chrono::hours unused_for = std::chrono::hours(0)) {
    for (auto& c : g_catalog)
        if (rty::download::discard(c.path, unused_for))
            LOG_INFO(g_log, "removed the unfinished download of %s", c.name.c_str());
}
static const std::chrono::hours UNFINISHED_KEPT(14 * 24);  ///< how long one waits for its next start
/// A model the Speech model page shows: what it is and what it costs.
struct ModelFacts {
    std::string value;        ///< its Model choice
    std::string name;         ///< its catalog name, or its file name
    uint64_t download_bytes;  ///< 0: not in a catalog
    uint64_t vram_bytes;      ///< 0: unknown
    std::wstring path;        ///< where it is, or goes when downloaded
};
static std::vector<ModelFacts> g_model_facts;     ///< every Model choice's facts, in the choices' order
static std::mutex g_fetch_mutex;                  ///< guards g_fetch_state
static rty::app::Download g_fetch_state;          ///< the download, for IPC `fetch` and the first run
static const UINT WM_MODEL_LOADED = WM_APP + 14;  ///< wParam: loaded; lParam: a std::string*, load_key()
static std::thread g_load;                        ///< a model loading, so the windows stay responsive
static std::atomic<bool> g_load_busy{false};      ///< g_load is still at it
/// lParam: a std::string*, "<plugin> <key> <value>" from a plugin's Host::set_field(), on any thread
static const UINT WM_PLUGIN_FIELD = WM_APP + 15;
static const UINT WM_RESULT_DELIVER = WM_APP + 16;  ///< lParam: a models::Result* the IPC proxy handed back
/// Scripts connected for results (IPC `results`). Never deleted: its connection threads are detached.
static rty::app::ResultStreams* g_streams = nullptr;

/// IPC `result <flags> <text>`: sends a result to the outputs as an engine would.
/// @param arg `<flags> [text]`; flags are partial, final, clear, paragraph joined by '+', e.g. final+paragraph.
/// @return The IPC reply.
static std::string result_command(const std::string& arg) {
    size_t sp = arg.find(' ');
    std::string flags = arg.substr(0, sp);
    rty::models::Result r;
    r.text = sp == std::string::npos ? "" : arg.substr(sp + 1);
    for (size_t start = 0; start <= flags.size();) {
        size_t end = flags.find('+', start);
        std::string f = flags.substr(start, end - start);
        if (f == "partial")
            r.flags |= rty::models::RESULT_PARTIAL;
        else if (f == "final")
            r.flags |= rty::models::RESULT_FINAL;
        else if (f == "clear")
            r.flags |= rty::models::RESULT_CLEAR;
        else if (f == "paragraph")
            r.flags |= rty::models::RESULT_NEW_PARAGRAPH;
        else
            return "err usage: result <partial|final|clear|paragraph, joined by +> [text]";
        if (end == std::string::npos) break;
        start = end + 1;
    }
    g_router->send(r);
    return "ok";
}

/// A loaded plugin's object by the plugin's name.
/// @tparam T Engine or Output.
/// @param all The instances.
/// @param name The plugin's name.
/// @return Its object, or nullptr.
template <class T>
static T* instance(std::vector<rty::plugins::Instance<T>>& all, const std::string& name) {
    for (auto& i : all)
        if (i.host->name() == name) return i.object.get();
    return nullptr;
}
using rty::narrow;
using rty::widen;
using rty::app::set_through;
using rty::app::show_image;

static std::mutex g_listen_mutex;  ///< guards g_listen
/// The "Listening" settings: speech detection (CFAR) and clip rules. Read by the pipeline thread.
static rty::audio::CfarConfig g_listen;

/// A device's ID, as `input.source` saves it and IPC names it: "WASAPI: Output: Speakers", "MME: Microphone: Mic". The
/// same in every language: source_device() reads it back.
/// @param d The device.
/// @return The ID.
static std::string source_id(const rty::audio::Device& d) {
    return std::string(rty::audio::driver_name(d.driver)) + (d.output ? ": Output: " : ": Microphone: ") + d.name;
}

/// The Sound choices users see: Sound on this PC, then each device by its Windows name, as the first run shows them.
/// The other drivers list the same devices again; a saved pick of theirs is kept as it is (IPC `capture` uses them).
/// @param choices Out: the saved values (source_id()).
/// @param labels Out: what each shows.
static void source_choices(std::vector<std::string>& choices, std::vector<std::string>& labels) {
    choices = {DEFAULT_SOURCE};
    labels = {DEFAULT_SOURCE_LABEL};
    for (auto& [id, d] : g_sources)
        if (d.driver == rty::audio::Driver::Wasapi) {
            choices.push_back(id);
            labels.push_back(d.name);  // greta: no "WASAPI: Microphone: "
        }
}

/// The Input page: Listen to, Engine, Model (files on disk and the engines' catalog) and Listening.
/// shortcut: model files are listed once at startup (devices are re-read every second); restart the app to see a
/// model file copied in by hand.
/// @param hwnd The subtitle window, told when the page changes.
/// @param exe_dir The folder r-tp0.exe is in, searched for models.
/// @param plugins The loaded plugins, for their engines and catalogs.
/// @return The page.
static rty::plugins::SettingsPage input_page(HWND hwnd, const std::wstring& exe_dir,
                                             const rty::plugins::Loader& plugins) {
    using F = rty::plugins::Field;
    // Usually there by now. A slow audio service doesn't hold up the start: refresh_devices() adds the devices then.
    if (auto listing = g_device_watch->take(1000)) {
        for (auto& d : listing->devices) {
            g_sources.push_back({source_id(d), d});
            if (d.output && d.is_default) g_default_output = d.name;
        }
        if (!listing->why.empty()) LOG_WARN(g_log, "%s", listing->why.c_str());
    } else {
        LOG_WARN(g_log, "Windows' audio service is slow: starting without the device list");
    }
    // Models: next to the .exe, its parent (a build folder in the source tree), then the user's
    // %LOCALAPPDATA%\R-TP0\models. Everything is per user: nothing machine-wide.
    std::vector<std::wstring> dirs = {exe_dir + L"\\models", exe_dir + L"\\..\\models"};
    if (!g_models_dir.empty()) dirs.push_back(g_models_dir);
    g_model_dirs = dirs;
    for (auto& dir : dirs) {
        std::error_code ec;
        for (auto& entry : std::filesystem::directory_iterator(dir, ec)) {
            if (_wcsicmp(entry.path().extension().c_str(), L".bin") != 0) continue;
            std::string label = rty::narrow(entry.path().filename());
            if (std::none_of(g_models.begin(), g_models.end(), [&](auto& m) { return m.first == label; }))
                g_models.push_back({label, entry.path()});
        }
    }
    // The engines' catalogs: the models not found above, offered for download, with their size and license.
    std::vector<rty::plugins::CatalogModel> catalog = rty::plugins::model_catalog(plugins, dirs);
    for (auto& m : g_models) {  // on disk: the catalog's facts when it knows the file
        ModelFacts f{m.first, m.first, 0, 0, m.second};
        for (auto& c : catalog)
            if (!c.path.empty() &&
                std::filesystem::path(c.path).filename() == std::filesystem::path(m.second).filename())
                f = {m.first, c.info->name, c.info->download_bytes, c.info->vram_bytes, m.second};
        g_model_facts.push_back(f);
    }
    for (auto& c : catalog) {
        const auto& m = *c.info;
        std::string url = m.url, file = url.substr(url.rfind('/') + 1);
        if (!g_catalog_url.empty()) url = g_catalog_url + "/" + file;
        // A model picked before its download was saved as its download entry; now it's the file.
        if (!c.path.empty() && g_settings->get("input", "model", "").rfind(std::string(m.name) + " (download ", 0) == 0)
            g_settings->set("input", "model", rty::narrow(std::filesystem::path(c.path).filename()));
        if (g_models_dir.empty() || !c.path.empty()) continue;
        std::string label = std::string(m.name) + " (download " + std::to_string(m.download_bytes >> 20) + " MB, " +
                            m.license + " license)";
        g_catalog.push_back({label, m.name, url, m.sha256, g_models_dir + L"\\" + widen(file)});
        g_model_facts.push_back({label, m.name, m.download_bytes, m.vram_bytes, g_catalog.back().path});
    }
    discard_downloads(UNFINISHED_KEPT);
    F source{"source",
             "Sound",
             F::Type::Choice,
             DEFAULT_SOURCE,
             0,
             0,
             {},
             false,
             "Where the voices come from. \"Sound on this PC\" is everything you hear: games, videos, calls",
             "What to listen to"};
    source_choices(source.choices, source.choice_labels);
    // A saved pick whose device is away now stays a choice: listening waits for it to come back.
    std::string saved = g_settings->get("input", "source", "");
    if (!saved.empty() && std::find(source.choices.begin(), source.choices.end(), saved) == source.choices.end())
        source.choices.push_back(saved);
    F engine{
        "engine", "Engine", F::Type::Choice, g_engines.empty() ? "(none)" : g_engines[0].host->name(), 0,
        0,        {},       false,           "What turns speech into text; plugins can add more",      "Speech model"};
    for (auto& e : g_engines) {  // shown by its plain name ("Whisper speech model"), saved by its plugin name
        engine.choices.push_back(e.host->name());
        engine.choice_labels.push_back(e.host->name());
        for (auto& p : plugins.plugins())
            if (p.info && p.name == e.host->name() && *p.info->display_name)
                engine.choice_labels.back() = p.info->display_name;
    }
    if (g_engines.empty()) engine.choices = engine.choice_labels = {"(none)"};
    F model{"model",
            "Model",
            F::Type::Choice,
            NO_MODEL,
            0,
            0,
            {},
            false,
            "Bigger models make fewer mistakes but need a stronger graphics card",
            "Speech model"};
    for (auto& m : g_models) model.choices.push_back(m.first);
    for (auto& c : g_catalog) model.choices.push_back(c.label);
    if (model.choices.empty())
        model.choices.push_back(NO_MODEL);
    else
        model.default_value = model.choices[0];
    // Prefer small: fast and good enough to start with. A file on disk over a download.
    for (auto& c : g_catalog)
        if (g_models.empty() && c.name.find("small") != std::string::npos) model.default_value = c.label;
    for (auto& m : g_models)
        if (m.first.find("small") != std::string::npos) model.default_value = m.first;
    rty::plugins::SettingsPage page;
    page.title = "Input";
    page.fields = {source, engine, model,
                   F{"listen",
                     "Listening",
                     F::Type::Bool,
                     "false",
                     0,
                     0,
                     {},
                     false,
                     "Starts or stops subtitles; Ctrl+Alt+L does the same",
                     "Start"}};
    page.on_change = [hwnd](const std::string& key, const std::string& value) {
        if (key == "source")
            g_input.source = value;
        else if (key == "engine")
            g_input.engine = value;
        else if (key == "model")
            g_input.model = value;
        else if (key == "listen")
            g_input.listen = value == "true";
        PostMessageW(hwnd, WM_INPUT_APPLY, 0, 0);  // starting can take seconds (model load): not inside the page
    };
    return page;
}

using rty::app::PillKind;
static rty::app::Pill g_pill;             ///< the message pill's messages (SPEC §5): never sent to the outputs
static rty::app::Overlay g_pill_overlay;  ///< shows it above the subtitle; a click meant for the game is never taken
static const UINT_PTR PILL_TIMER = 42;    ///< ends a short message; twice a second while progress shows
static const UINT WM_PILL = WM_APP + 17;  ///< lParam: a PillMessage* from any thread (nullptr: progress ended)

/// Shows a message on the pill above the subtitle, on the UI thread. A warning also goes to the log (its lasting
/// sign is the tray icon's badge, from the warning's state).
/// @param subtitle The subtitle window.
/// @param kind Its kind.
/// @param text What it says.
/// @param ms How long it stays; 0: its kind's time (Pill).
/// @param progress For progress: how far, 0..1, for its bar; negative: no bar.
/// @param download It's about a download: outdated once one starts or ends.
static void pill(HWND subtitle, PillKind kind, const std::string& text, int ms = 0, float progress = -1,
                 bool download = false);
static void refresh_pill(HWND subtitle);

/// pill() from any thread.
/// @param subtitle The subtitle window.
/// @param kind Its kind.
/// @param text What it says.
/// @param ms How long it stays; 0: its kind's time.
/// @param progress For progress: how far, 0..1; negative: no bar.
/// @param download It's about a download: outdated once one starts or ends.
static void post_pill(HWND subtitle, PillKind kind, const std::string& text, int ms = 0, float progress = -1,
                      bool download = false) {
    PostMessageW(subtitle, WM_PILL, (WPARAM)ms, (LPARAM) new rty::app::PillMessage{kind, text, progress, download});
}

/// The Input page's Model choice for a catalog model: its download entry, or its file's name if it was on disk at
/// start.
/// @param name The model's name in the catalog.
/// @return The choice; "" if it's neither.
static std::string model_choice(const std::string& name) {
    for (auto& c : g_catalog)
        if (c.name == name) return c.label;
    for (auto& c : rty::plugins::model_catalog(*g_plugins, g_model_dirs))
        if (c.info->name == name && !c.path.empty()) return rty::narrow(std::filesystem::path(c.path).filename());
    return "";
}

/// Downloads a catalog model on its own thread, the progress shown as the subtitle. When it's in (WM_FETCH_DONE),
/// the Input page is applied again, so listening starts. One at a time: while one runs, this only says so.
/// @param hwnd The subtitle window, told when it's done.
/// @param m The model.
/// @return False if a download was already running.
static bool start_fetch(HWND hwnd, const CatalogModel& m) {
    if (g_fetch.joinable()) {
        LOG_INFO(g_log, "not downloading %s: %s is already downloading", m.name.c_str(), g_fetching.c_str());
        pill(hwnd, PillKind::Info, "The speech model is already downloading", rty::app::Pill::SHORT_MS, -1, true);
        return false;
    }
    LOG_INFO(g_log, "downloading the model %s from %s", m.name.c_str(), m.url.c_str());
    g_fetching = m.name;
    g_pill.end_download_news();  // of the one before: cancelled, or failed
    refresh_pill(hwnd);
    if (g_window) g_window->refresh_models();
    g_fetch_stop = false;
    {
        std::lock_guard<std::mutex> lock(g_fetch_mutex);
        g_fetch_state = {rty::app::Download::Phase::Running, m.name};
    }
    g_fetch = std::thread([hwnd, m] {
        std::error_code ec;
        std::filesystem::create_directories(std::filesystem::path(m.path).parent_path(), ec);
        // Shown once per percent, and once a second so a slow download still moves (its rate and time left).
        auto start = std::chrono::steady_clock::now();
        rty::download::Rate rate;
        int shown = -1, logged = -1;
        double shown_at = -1;
        auto progress = [&](uint64_t got, uint64_t total) {
            double now = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
            rate.add(now, got);
            int percent = total ? int(got * 100 / total) : 0;
            if (percent == shown && now - shown_at < 1) return;
            shown = percent;
            shown_at = now;
            std::string state = m.name + ": " + rty::download::describe(got, total, rate.bytes_per_second());
            {
                std::lock_guard<std::mutex> lock(g_fetch_mutex);
                g_fetch_state = {rty::app::Download::Phase::Running, m.name, got, total, rate.bytes_per_second()};
            }
            if (percent / 10 != logged) {  // every 10%: the rate and the size are for the log, not the pill
                logged = percent / 10;
                LOG_INFO(g_log, "downloading %s", state.c_str());
            }
            // The pill says it in words, no abbreviations; the rate is in the log.
            std::string left = rty::download::time_left(got, total, rate.bytes_per_second());
            post_pill(
                hwnd, PillKind::Progress,
                "Downloading the speech model · " + std::to_string(percent) + "%" + (left.empty() ? "" : " · " + left),
                0, total ? float(got) / float(total) : -1);
        };
        auto begun = [&](uint64_t from, const std::string& over) {
            if (from) LOG_INFO(g_log, "going on with the download of %s at %d MB", m.name.c_str(), int(from >> 20));
            if (over.empty()) return;
            LOG_INFO(g_log, "the download of %s starts over: %s", m.name.c_str(), over.c_str());
            post_pill(hwnd, PillKind::Info, "The download starts over: " + over, 0, -1, true);
        };
        std::string why;
        rty::download::fetch(m.url, m.sha256, m.path, progress, g_fetch_stop, why, begun);
        PostMessageW(hwnd, WM_FETCH_DONE, 0, (LPARAM) new std::string(why));
    });
    return true;
}

/// The download in IPC `fetch`'s words, which never change with the language.
/// @param d The download.
/// @return The reply.
static std::string fetch_reply(const rty::app::Download& d) {
    using Phase = rty::app::Download::Phase;
    switch (d.phase) {
    case Phase::Running:
        return "ok downloading " + d.model + ": " +
               (d.got || d.total ? rty::download::describe(d.got, d.total, d.bytes_per_second) : "starting");
    case Phase::Done:
        return "ok done " + d.model + ", verified (SHA-256)";
    case Phase::Cancelled:
        return "ok cancelled";
    case Phase::Failed:
        return "err " + d.error;
    default:
        return "ok idle";
    }
}

/// Stops the download, if one runs: waits for its thread and says so on the subtitle. The next one goes on there.
/// @param hwnd The subtitle window.
/// @return False if nothing was downloading.
static bool cancel_fetch(HWND hwnd) {
    if (!g_fetch.joinable()) return false;
    g_fetch_stop = true;
    g_fetch.join();  // gives up within 200 ms (download::fetch's poll)
    g_fetch_stop = false;
    MSG done;  // it said it's done (stopped): that's this, already handled
    while (PeekMessageW(&done, hwnd, WM_FETCH_DONE, WM_FETCH_DONE, PM_REMOVE)) delete (std::string*)done.lParam;
    LOG_INFO(g_log, "cancelled the download of %s", g_fetching.c_str());
    {
        std::lock_guard<std::mutex> lock(g_fetch_mutex);
        g_fetch_state = {rty::app::Download::Phase::Cancelled, g_fetching};
    }
    // Its progress still queued is old now: dropped, so it can't come back after "Download cancelled".
    MSG queued;
    std::vector<rty::app::PillMessage> others;
    while (PeekMessageW(&queued, hwnd, WM_PILL, WM_PILL, PM_REMOVE)) {
        std::unique_ptr<rty::app::PillMessage> m((rty::app::PillMessage*)queued.lParam);
        if (m && m->kind != PillKind::Progress) others.push_back(*m);
    }
    for (auto& m : others) pill(hwnd, m.kind, m.text, 0, m.progress, m.download);
    g_pill.end_progress();
    pill(hwnd, PillKind::Info, "Download cancelled", rty::app::Pill::SHORT_MS, -1, true);
    g_fetching.clear();
    return true;
}

/// Every plugin found, a line each: loaded ones with their kind and version, rejected ones with the reason.
/// @param plugins The loader.
/// @return The lines.
static std::vector<std::string> plugin_lines(const rty::plugins::Loader& plugins) {
    std::vector<std::string> out;
    for (auto& p : plugins.plugins())
        out.push_back(p.info ? p.name + " " + rty::plugins::kind_name(p.info->kind) + " " + p.info->version
                             : p.name + " REJECTED " + p.error);
    return out;
}

/// Windows' name and version, as Settings > System > About shows them ("Windows 11 Pro 24H2, build 26100").
/// @return It, or "Windows" if the registry doesn't say.
static std::string windows_version() {
    auto read = [](const wchar_t* name) {
        wchar_t buf[128];
        DWORD size = sizeof buf;
        return RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", name, RRF_RT_REG_SZ,
                            nullptr, buf, &size) == ERROR_SUCCESS
                   ? narrow(buf)
                   : std::string();
    };
    std::string product = read(L"ProductName"), display = read(L"DisplayVersion"), build = read(L"CurrentBuild");
    // ProductName still says "Windows 10" on Windows 11; build 22000 and up is 11.
    if (!build.empty() && std::atoi(build.c_str()) >= 22000 && product.rfind("Windows 10", 0) == 0)
        product.replace(8, 2, "11");
    std::string out = product.empty() ? "Windows" : product;
    if (!display.empty()) out += " " + display;
    if (!build.empty()) out += ", build " + build;
    return out;
}

/// About's Copy details, for a bug report: nothing that was said, no paths, no device names (they can hold a person's
/// name), so it can go into a public issue as it is.
/// @param plugins The loader, for the plugins and their versions.
/// @param window The settings window, for the plugin pages' settings.
/// @return The text, CRLF line ends.
static std::wstring details_text(const rty::plugins::Loader& plugins, const rty::app::SettingsWindow& window) {
    std::string t = "R-TP0 " RTY_VERSION "\r\n" + windows_version() + "\r\n";
    if (auto gpu = rty::gpu_info())
        t += "Graphics card: " + gpu->name + ", " + std::to_string((gpu->total_bytes + (1 << 29)) >> 30) + " GB\r\n";
    else
        t += "Graphics card: none found\r\n";
    t += "\r\nPlugins:\r\n";
    for (auto& line : plugin_lines(plugins)) t += "  " + line + "\r\n";
    t += "\r\nSettings:\r\n";
    for (auto& [k, v] : rty::presets::style_values(g_style)) t += "  style." + k + "=" + v + "\r\n";
    for (auto& line : window.plain_settings()) t += "  " + line + "\r\n";
    return widen(t);
}

/// What a report sends with it: Copy details' text (the latest warning goes on top once Home keeps it, #111).
/// @return The text, UTF-8.
static std::string report_details() {
    rty::app::AboutPage* about = g_window ? g_window->about() : nullptr;
    return about ? narrow(about->details()) : std::string();
}

/// IPC `report url "<what went wrong>"`: the URL Report a problem's Continue would open for that text; it opens
/// nothing.
/// @param arg The subcommand.
/// @return The reply.
static std::string report_command(const std::string& arg) {
    if (!g_window || !g_window->about() || !g_report) return "err still starting";
    auto unquote = [](std::string s) {
        if (s.size() >= 2 && s.front() == '"' && s.back() == '"') s = s.substr(1, s.size() - 2);
        return s;
    };
    if (arg.rfind("url ", 0) == 0)
        return "ok " + rty::app::report::url(RTY_VERSION, unquote(arg.substr(4)), report_details());
    rty::app::ReportWindow& w = *g_report;
    if (arg == "show")
        w.show(nullptr);
    else if (arg == "close")
        w.close();
    else if (arg.rfind("type ", 0) == 0)
        w.set_what(widen(unquote(arg.substr(5))));
    else if (arg == "expand on" || arg == "expand off")
        w.expand(arg == "expand on");
    else if (arg == "copy") {  // copied: the rows follow, the line under the buttons with them
        if (!w.visible()) return "err the report window is hidden";
        if (!w.can_continue()) return "err nothing to copy yet";
        if (!w.copy()) return "err clipboard busy";
    } else if (arg == "url")
        return w.visible() ? "ok " + w.url() : "err the report window is hidden";
    else if (!arg.empty())
        return rty::app::commands::USAGE;
    std::string out = std::string("ok visible=") + (w.visible() ? "1" : "0");
    if (!w.visible()) return out;
    out += std::string(" continue=") + (w.can_continue() ? "on" : "off");
    for (auto& l : w.describe()) out += " | " + l;
    return out;
}

/// IPC `plugins-page [info|advanced on|off|toggle <output> on|off|link <name>]`: the Plugins page. `link` answers
/// with where a row leads and opens nothing.
/// @param arg The subcommand; "" lists the page's rows.
/// @return The reply.
static std::string plugins_page_command(const std::string& arg) {
    rty::app::PluginsPage* page = g_window ? g_window->plugins_view() : nullptr;
    if (!page) return "err still starting";
    if (arg.empty()) {
        std::string out = "ok";
        for (auto& l : page->describe()) out += (out == "ok" ? " " : " | ") + l;
        return out;
    }
    if (arg == "info") {  // the info bar, its lines joined with " | "
        std::string text = narrow(page->info_text()), out = "ok ";
        for (char c : text) out += c == '\n' ? std::string(" | ") : std::string(1, c);
        return out;
    }
    if (arg == "advanced on" || arg == "advanced off") {
        page->set_advanced(arg == "advanced on");
        return "ok";
    }
    if (arg.rfind("toggle ", 0) == 0) {
        size_t sp = arg.rfind(' ');
        std::string output = arg.substr(7, sp - 7), state = arg.substr(sp + 1);
        if (sp <= 7 || (state != "on" && state != "off")) return "err usage: plugins-page toggle <output> on|off";
        return page->toggle(output, state == "on") ? "ok" : "err no toggle for " + output;
    }
    if (arg.rfind("link ", 0) == 0) {
        std::string t = page->target(arg.substr(5));
        return t.empty() ? "err no link for " + arg.substr(5) : "ok " + t;
    }
    return rty::app::commands::USAGE;
}

/// IPC `about [link <name>|autostart [on|off]|details|copy]`: the About and help page. Links answer with their
/// target and open nothing, so tests never open a browser.
/// @param arg The subcommand; "" lists the page's rows.
/// @return The reply.
static std::string about_command(const std::string& arg) {
    rty::app::AboutPage* about = g_window ? g_window->about() : nullptr;
    if (!about) return "err still starting";
    auto join = [](const std::vector<std::string>& lines) {
        std::string out = "ok";
        for (auto& l : lines) out += (out == "ok" ? " " : " | ") + l;
        return out;
    };
    if (arg.empty()) return join(about->describe());
    if (arg.rfind("link ", 0) == 0) {
        std::wstring t = about->target(arg.substr(5));
        return t.empty() ? "err no link " + arg.substr(5) : "ok " + narrow(t);
    }
    if (arg == "autostart" || arg == "autostart on" || arg == "autostart off") {
        if (arg != "autostart" && !about->set_autostart(arg == "autostart on")) return "err the registry refused";
        return std::string("ok autostart=") + (about->autostart() ? "on" : "off");
    }
    if (arg == "details") {  // one line per IPC reply: its lines joined with " | "
        std::vector<std::string> lines;
        std::string text = narrow(about->details()), line;
        for (char c : text)
            if (c == '\n') {
                lines.push_back(line);
                line.clear();
            } else if (c != '\r') {
                line += c;
            }
        if (!line.empty()) lines.push_back(line);
        return join(lines);
    }
    if (arg == "copy") return about->copy_details() ? "ok " + narrow(about->details_note()) : "err clipboard busy";
    if (arg == "run-setup") return about->run_setup() ? "ok" : "err no first run";
    return rty::app::commands::USAGE;
}

/// The audio device a source choice means; one away now is remembered from its ID, so listening can wait for it.
/// @param id The choice's saved value (source_id()).
/// @return The device; for one not listed now, its name, kind and driver come from the ID.
static rty::audio::Device source_device(const std::string& id) {
    for (auto& s : g_sources)
        if (s.first == id) return s.second;
    rty::audio::Device d;
    for (auto driver : {rty::audio::Driver::Wasapi, rty::audio::Driver::DirectSound, rty::audio::Driver::Mme})
        for (bool output : {true, false}) {
            d = {"", output, driver};
            std::string prefix = source_id(d);
            if (id.rfind(prefix, 0) == 0) return d.name = id.substr(prefix.size()), d;
        }
    return {id, false, rty::audio::Driver::Wasapi};  // not a device ID: listening waits for it in vain
}

/// Devices come and go: g_device_watch lists them every second, and the Input page's choices follow the list.
static void refresh_devices() {
    auto listing = g_device_watch->take();
    if (!listing) return;
    std::vector<std::pair<std::string, rty::audio::Device>> now;
    for (auto& d : listing->devices) {
        now.push_back({source_id(d), d});
        if (d.output && d.is_default) g_default_output = d.name;
    }
    auto same = [](auto& a, auto& b) { return a.first == b.first; };
    if (now.size() == g_sources.size() && std::equal(now.begin(), now.end(), g_sources.begin(), same)) return;
    for (auto& s : now)
        if (std::find_if(g_sources.begin(), g_sources.end(), [&](auto& o) { return o.first == s.first; }) ==
            g_sources.end())
            LOG_INFO(g_log, "audio device added: %s", s.first.c_str());
    for (auto& s : g_sources)
        if (std::find_if(now.begin(), now.end(), [&](auto& o) { return o.first == s.first; }) == now.end())
            LOG_INFO(g_log, "audio device gone: %s", s.first.c_str());
    g_sources = now;
    std::vector<std::string> choices, labels;
    source_choices(choices, labels);
    g_window->set_choices("input", "source", choices, labels);
}

/// Home's bar when there's no model to listen with (greta's "Every message"): its button downloads the catalog's
/// recommended model ("Download Balanced (181 MB)"), or opens Speech model when there's none to download.
/// @return The warning.
static rty::app::Warning no_model_warning() {
    rty::app::Warning w{"listen",
                        L"There's no speech model yet",
                        L"R-TP0 needs one to turn speech into text. Download one in Speech model.",
                        L"Open Speech model",
                        L"",
                        [] { g_window->select_page(rty::app::page_id::SPEECH_MODEL); }};
    for (auto& c : rty::plugins::model_catalog(*g_plugins, g_model_dirs))
        for (auto& offered : g_catalog)
            if (c.info->recommended && c.info->title && offered.name == c.info->name) {
                std::wstring title = widen(c.info->title);
                w.text =
                    L"R-TP0 needs one to turn speech into text. Download one: " + title + L" takes about 2 minutes.";
                w.action = L"Download " + title + L" (" + std::to_wstring(c.info->download_bytes >> 20) + L" MB)";
                w.act = [label = offered.label] {  // pick it; listening downloads it, then starts
                    g_window->plugin_setting("input model " + label);
                    g_window->plugin_setting("input listen true");
                };
            }
    return w;
}

/// What a load depends on: when it changes, the model is loaded again.
/// @param engine The engine plugin.
/// @param path The model file.
/// @return "<engine>|<path>|<the engine's device>".
static std::string load_key(const std::string& engine, const std::string& path) {
    return engine + "|" + path + "|" + g_engine_device[engine];
}

/// Stops the pipeline. The clip it was hearing gets no final text any more, so its provisional words go.
static void stop_listening() {
    const bool ran = g_pipeline->running();
    g_pipeline->stop();
    if (ran && g_router) g_router->send(rty::models::Result{"", rty::models::RESULT_PARTIAL});
}

/// Brings the pipeline in line with the Input page. On failure listening is switched off again and the user told.
/// @param hwnd The subtitle window, the message box's owner.
static void apply_input(HWND hwnd) {
    if (g_input == g_input_applied) return;
    bool was_listening = g_input_applied.listen;
    g_input_applied = g_input;
    stop_listening();
    if (!g_input.listen) {
        // Turning listening off cancels a download; one the first run started goes on while not listening.
        if (was_listening) cancel_fetch(hwnd);
        return;
    }
    std::string why;
    rty::app::Warning fail;  // Home's bar for why, in plain words (greta's "Every message"); none: the raw reason
    auto* engine = instance(g_engines, g_input.engine);
    const std::wstring* model = nullptr;
    for (auto& m : g_models)
        if (m.first == g_input.model) model = &m.second;
    const CatalogModel* fetchable = nullptr;
    for (auto& c : g_catalog)
        if (c.label == g_input.model) fetchable = &c;
    std::error_code ec;
    if (fetchable && std::filesystem::exists(fetchable->path, ec)) model = &fetchable->path;
    rty::audio::Device chosen = source_device(g_input.source);
    const rty::audio::Device* device = g_input.source == DEFAULT_SOURCE ? nullptr : &chosen;
    std::string loaded = load_key(g_input.engine, model ? rty::narrow(*model) : "");
    // The words are plain (Ada's messages spec); the technical reason goes to the log and Home's Details.
    if (!engine) {
        LOG_WARN(g_log, "no engine plugin is loaded");
        why = "A part of R-TP0 is missing. The speech model plugin didn't load. Install R-TP0 again to bring it back.";
        fail = {"listen",
                L"A part of R-TP0 is missing",
                L"The speech model plugin didn't load. Install R-TP0 again to bring it back.",
                L"Download R-TP0 again \u2197",
                L"No engine plugin is loaded.",
                [] {
                    ShellExecuteW(nullptr, L"open", L"https://github.com/cag0x/R-TP0/releases/latest", nullptr, nullptr,
                                  SW_SHOWNORMAL);
                }};
    } else if (!model && fetchable) {
        rty::app::clear_warning("listen");           // being fixed: the download shows on the pill
        return (void)start_fetch(hwnd, *fetchable);  // listening starts when it's in
    } else if (!model) {
        LOG_WARN(g_log, "no model file %s in %s", g_input.model.c_str(), rty::narrow(g_models_dir).c_str());
        why =
            "There's no speech model yet. R-TP0 needs one to turn speech into text. Download one: Balanced takes "
            "about 2 minutes.";
        fail = no_model_warning();
        fail.details = widen("No model file " + g_input.model + " in " + rty::narrow(g_models_dir) + ".");
    } else if (g_loaded_model != loaded) {
        // Loads on its own thread (seconds for big models); WM_MODEL_LOADED applies the Input page again.
        if (g_load.joinable()) return;  // one at a time: when it's done the Input page is applied again
        g_loaded_model.clear();
        pill(hwnd, PillKind::Progress, "Loading the speech model…");
        g_load_busy = true;
        g_load = std::thread([hwnd, engine, path = *model, loaded] {
            g_pipeline->wait_idle();  // a clip from before may still be in the engine
            bool ok = engine->load(path);
            g_load_busy = false;
            PostMessageW(hwnd, WM_MODEL_LOADED, ok, (LPARAM) new std::string(loaded));
        });
        return;
    }
    if (why.empty()) {
        rty::audio::CfarConfig config;
        {
            std::lock_guard<std::mutex> lock(g_listen_mutex);
            config = g_listen;
        }
        if (g_pipeline->start(engine, device, config, why)) {
            rty::app::clear_warning("listen");
            return;
        }
        why = "Can't listen: " + why;
    }
    LOG_WARN(g_log, "not listening: %s", why.c_str());
    g_input.listen = g_input_applied.listen = false;
    g_window->plugin_setting("input listen false");
    pill(hwnd, PillKind::Warning, why);  // never a box: it would pop up over a game
    if (fail.id.empty()) fail = {"listen", L"Couldn't start listening", widen(why), L"Try again"};  // M3 makes it plain
    rty::app::set_warning(fail);                                                                    // Home, until fixed
}

/// IPC `detect <engine> <audio file>`: the live pipeline's speech detection and transcription, over a file.
/// @param arg `<engine> <audio file>`.
/// @return The IPC reply: the counts, then ` | ` and each clip's time, length and text.
static std::string detect_command(const std::string& arg) {
    size_t sp = arg.find(' ');
    auto* engine = instance(g_engines, arg.substr(0, sp));
    if (!engine || sp == std::string::npos) return "err usage: detect <engine plugin> <audio file>";
    std::vector<float> samples;
    std::string why;
    if (!rty::audio::read_file(widen(arg.substr(sp + 1)), samples, why)) return "err " + why;
    rty::audio::CfarConfig config;
    {
        std::lock_guard<std::mutex> lock(g_listen_mutex);
        config = g_listen;
    }
    std::vector<rty::audio::Detector*>
        detectors;  // empty: the CFAR; the voice model only while listening doesn't use it
    if (config.by_voice && voice_detector() && !g_pipeline->running()) detectors = {voice_detector()};
    auto run = rty::pipeline::run_offline(samples, config, *engine, nullptr, detectors);
    char head[160];
    std::snprintf(head, sizeof head, "ok clips=%zu alarm_cells=%lld/%lld delay=%dms", run.clips.size(),
                  run.stats.alarms, run.stats.cells, config.delay_ms());
    std::string out = head;
    for (auto& c : run.clips) {
        char at[96];
        std::snprintf(at, sizeof at, " | %.1fs +%.1fs speech=%dms%s:", c.start_ms / 1000.0,
                      (c.end_ms - c.start_ms) / 1000.0, c.speech_ms, c.continues ? " cont" : "");
        out += at + (c.text.empty() ? "" : " " + c.text);
        LOG_INFO(g_log, "detect%s", at);
    }
    return out;
}

/// Whether one of the app's own windows is in front (Settings, the first run): they show a download's progress
/// themselves, so the pill doesn't repeat it (greta).
/// @param subtitle The subtitle window, which doesn't count.
/// @return True if so.
static bool own_window_in_front(HWND subtitle) {
    HWND front = GetForegroundWindow();
    DWORD pid = 0;
    GetWindowThreadProcessId(front, &pid);
    return front && front != subtitle && pid == GetCurrentProcessId();
}

/// Draws the pill as it is now and puts it just above the subtitle (below it if there's no room above), or hides it.
/// It shows even while the subtitle is hidden: messages aren't subtitles.
/// @param subtitle The subtitle window.
static void refresh_pill(HWND subtitle) {
    int64_t now = (int64_t)GetTickCount64();
    std::optional<rty::app::PillMessage> m = g_pill.current(now);
    int64_t next = g_pill.next_change(now);
    if (m && m->kind == PillKind::Progress) {
        // shortcut: polled twice a second, for the window in front; an event hook would be exact.
        next = next < 0 ? 500 : std::min<int64_t>(next, 500);
        if (own_window_in_front(subtitle)) m.reset();
    }
    KillTimer(subtitle, PILL_TIMER);
    if (next >= 0) SetTimer(subtitle, PILL_TIMER, (UINT)std::max<int64_t>(next, 10), nullptr);
    if (!m || !g_window) {
        g_pill_overlay.hide();
        return;
    }
    g_pill_overlay.open({});
    const rty::app::Palette& p = g_window->colors();
    auto rgba = [](COLORREF c) { return rty::color::Rgba{GetRValue(c), GetGValue(c), GetBValue(c), 255}; };
    rty::render::PillLook look{rgba(p.surface), rgba(p.border), rgba(p.text),
                               rgba(m->kind == PillKind::Warning ? p.warn : p.accent), rgba(p.accent),
                               g_window->fonts().text_face, g_window->fonts().icon_face, rty::app::px(100) / 100.0f,
                               // as the subtitle (points, 4/3 px each at 100 %), but never too small to read (Ada)
                               std::clamp(g_style.font_size * 4.0f / 3.0f, 14.0f, 20.0f)};
    // Segoe Fluent Icons / MDL2 Assets: Info, Warning, Download.
    wchar_t icon = m->kind == PillKind::Warning ? 0xE7BA : m->progress >= 0 ? 0xE896 : 0xE946;
    RECT r;
    GetWindowRect(subtitle, &r);
    // The subtitle's width, but no wider than 40 times the text (Ben, Ada): a whole line over a game is long to read.
    int width = std::min<int>(r.right - r.left, (int)std::lround(look.text_px * 40 * look.scale));
    int lines = m->kind == PillKind::Warning ? 2 : 1;  // a warning's fix comes last: it wraps rather than being cut
    rty::render::Image image = rty::render::draw_pill(widen(m->text), icon, m->progress, width, look, lines);
    MONITORINFO mi{sizeof mi};
    GetMonitorInfoW(MonitorFromWindow(subtitle, MONITOR_DEFAULTTONEAREST), &mi);
    int gap = rty::app::px(8), x = (r.left + r.right - image.width) / 2, y = r.top - gap - image.height;
    if (y < mi.rcMonitor.top) y = r.bottom + gap;
    g_pill_overlay.show(image, {x, y});
}

static void pill(HWND subtitle, PillKind kind, const std::string& text, int ms, float progress, bool download) {
    if (!g_pill.show({kind, text, progress, download}, (int64_t)GetTickCount64(), ms)) return;
    if (kind == PillKind::Warning) {  // also where it's seen after the pill is gone
        LOG_WARN(g_log, "told the user: %s", text.c_str());
    }
    refresh_pill(subtitle);
}

/// Redraws the subtitle with per-pixel transparency. The box height fits the text and grows downward: the top edge
/// stays put.
/// @param hwnd The subtitle window.
static void relayout(HWND hwnd) {
    RECT r;
    GetWindowRect(hwnd, &r);
    const bool hint = g_text.empty() && editing();
    const std::wstring& text = hint ? EDIT_HINT : g_text;
    rty::render::Style style = g_style;
    if (editing() && g_hover) {  // edit mode: the mouse over it highlights its frame, so it reads as movable
        DWORD argb = 0;
        BOOL opaque;
        if (FAILED(DwmGetColorizationColor(&argb, &opaque))) argb = 0xFF0078D4;  // Windows' default blue
        style.background_border = true;
        style.background_border_color = {(uint8_t)(argb >> 16), (uint8_t)(argb >> 8), (uint8_t)argb, 255};
        style.background_border_width = std::max(style.background_border_width, 3);
    }
    rty::render::Image image = rty::render::draw(text, r.right - r.left, style, hint ? text.size() : g_settled);
    if (!image.bitmap) {
        LOG_ERROR(g_log, "can't draw the subtitle (%dx? px)", (int)(r.right - r.left));
        return;
    }
    if (editing() && !g_hover) {  // move mode: a dashed frame; the hover's solid one says it can be grabbed
        COLORREF a = g_window->colors().accent;
        rty::render::draw_move_frame(image, {GetRValue(a), GetGValue(a), GetBValue(a), 255}, g_style.scale);
    }
    DIBSECTION dib;
    // No text: the box isn't drawn, but the window stays (shown, sized): its see-through pixels let every click
    // through.
    if (text.empty() && GetObject(image.bitmap, sizeof dib, &dib))
        memset(dib.dsBm.bmBits, 0, (size_t)image.width * image.height * 4);
    DeleteObject(g_image.bitmap);
    g_image = image;

    show_image(hwnd, {r.left, r.top}, image);  // the top stays put: new lines go below, so read lines never move (user)
    place_move_bar(hwnd);
    draw_row(hwnd);
}

/// The Shortcuts page: global hotkeys (they work while a game has focus). The hotkey id is the index + 1.
struct Shortcut {
    const char* key;            ///< its settings key and IPC name
    const char* label;          ///< what the page shows
    const char* default_combo;  ///< the hotkey until the user sets another
    const char* description;    ///< the page's one plain sentence for it
};
/// Every shortcut, in the page's order.
static const Shortcut SHORTCUTS[] = {
    {"listen", "Start or stop listening", "Ctrl+Alt+L", ""},  // greta, D15: the one used most, first
    {"debug", "Open or close Settings", "Ctrl+Alt+U", ""},
    {"subtitle", "Show or hide subtitles on screen", "Ctrl+Alt+S",
     "Hides them without stopping listening; press again to show them"},
    {"clear", "Clear the subtitles", "Ctrl+Alt+X", "Removes the text on screen"},
};
/// A shortcut's default keys, by its key: SHORTCUTS' order is the page's and may change.
/// @param key A SHORTCUTS key.
/// @return Its default_combo.
static const char* default_keys(const std::string& key) {
    for (auto& s : SHORTCUTS)
        if (key == s.key) return s.default_combo;
    return "";
}
/// wParam: index into SHORTCUTS; lParam: a std::string*, its keys; told after the page is up
static const UINT WM_SHORTCUT_TAKEN = WM_APP + 12;

/// The Shortcuts page: a hotkey field per SHORTCUTS entry.
/// @param hwnd The window the hotkeys are registered to.
/// @return The page.
static rty::plugins::SettingsPage shortcuts_page(HWND hwnd) {
    rty::plugins::SettingsPage page;
    page.title = "Shortcuts";
    page.description = "These keys work everywhere, also inside games";  // once, not on every row (greta, D14)
    for (auto& s : SHORTCUTS)
        page.fields.push_back(
            {s.key, s.label, rty::plugins::Field::Type::Hotkey, s.default_combo, 0, 0, {}, false, s.description});
    page.on_change = [hwnd](const std::string& key, const std::string& value) {
        for (size_t i = 0; i < std::size(SHORTCUTS); ++i) {
            if (key != SHORTCUTS[i].key) continue;
            UnregisterHotKey(hwnd, (int)i + 1);
            rty::hotkey::Combo c;
            std::string why;
            if (ipc_port() != IPC_PORT) return;  // a test copy (--ipc-port): no global keys, so copies never clash
            if (!rty::hotkey::parse(value, c, why) || !c.vk ||
                RegisterHotKey(hwnd, (int)i + 1, c.mods | MOD_NOREPEAT, c.vk)) {  // none, or it's ours now
                rty::app::clear_warning(std::string("shortcut:") + SHORTCUTS[i].key);
                return;
            }
            LOG_WARN(g_log, "%s (%s) is already taken by another app", value.c_str(), SHORTCUTS[i].label);
            PostMessageW(hwnd, WM_SHORTCUT_TAKEN, i, (LPARAM) new std::string(value));
        }
    };
    return page;
}

/// Does what a shortcut does, as if it was pressed.
/// @param key A SHORTCUTS key.
/// @return The IPC reply.
static std::string run_shortcut(const std::string& key) {
    if (key == "debug") {
        g_window->set_visible(!g_window->visible());
    } else if (key == "listen") {
        g_window->plugin_setting(std::string("input listen ") + (g_input.listen ? "false" : "true"));
    } else if (key == "subtitle") {
        const auto* row = g_router->find("on-screen");
        g_router->set_enabled("on-screen", !row->running);
        g_window->refresh_outputs();
    } else if (key == "clear") {
        rty::models::Result r;
        r.flags = rty::models::RESULT_CLEAR;
        g_on_screen->on_result(r);
    } else {
        return "err no shortcut " + key;
    }
    LOG_INFO(g_log, "shortcut %s", key.c_str());
    return "ok " + key;
}

/// The Settings page's style, kept in [style]; values that aren't valid are logged and skipped.
/// @param settings The settings file.
static void load_style(const rty::settings::Store& settings) {
    std::vector<std::string> problems;
    rty::presets::apply_style(
        [&](const std::string& k, std::string& v) {
            v = settings.get("style", k, "");
            return settings.has("style", k);
        },
        g_style, problems);
    for (auto& p : problems) LOG_WARN(g_log, "saved style.%s", p.c_str());
}

/// Writes the style to [style].
/// @param settings The settings file.
static void save_style(rty::settings::Store& settings) {
    for (auto& [k, v] : rty::presets::style_values(g_style)) settings.set("style", k, v);
}

/// IPC `get <key>` / `set <key> <value>` for the subtitle style.
/// @param hwnd The subtitle window, redrawn after a set.
/// @param set True for set.
/// @param arg `<key>` or `<key> <value>`.
/// @return The IPC reply.
static std::string style_command(HWND hwnd, bool set, const std::string& arg) {
    size_t sp = arg.find(' ');
    std::string key = arg.substr(0, sp);
    std::string value = sp == std::string::npos ? "" : arg.substr(sp + 1);
    if (set && value.empty()) return rty::app::commands::USAGE;

    const rty::render::ColorField* color = nullptr;
    for (auto& candidate : rty::render::COLOR_FIELDS)
        if (key == candidate.key) color = &candidate;
    const rty::render::BoolField* on_off = nullptr;
    for (auto& candidate : rty::render::BOOL_FIELDS)
        if (key == candidate.key) on_off = &candidate;

    if (key == "font") {
        if (set) g_style.font = widen(value);
    } else if (on_off) {
        if (set && value != "true" && value != "false") return "err " + key + " must be true or false";
        if (set) g_style.*on_off->field = value == "true";
        value = g_style.*on_off->field ? "true" : "false";
    } else if (color) {
        rty::color::Rgba c;
        if (set && !rty::color::parse(value, c)) return "err " + key + " must be #RRGGBB or #RRGGBBAA";
        if (set) g_style.*color->field = c;
        value = rty::color::format(g_style.*color->field);
    } else {
        const rty::render::IntField* f = nullptr;
        for (auto& candidate : rty::render::INT_FIELDS)
            if (key == candidate.key) f = &candidate;
        if (!f) return "err unknown setting: " + key;
        if (set) {
            char* end;
            long v = std::strtol(value.c_str(), &end, 10);
            if (*end || v < f->min || v > f->max)
                return "err " + key + " must be " + std::to_string(f->min) + "-" + std::to_string(f->max);
            g_style.*f->field = (int)v;
        }
        value = std::to_string(g_style.*f->field);
    }
    if (key == "font") value = narrow(g_style.font);
    if (set) {
        relayout(hwnd);
        g_window->sync_settings();
        save_style(*g_settings);
        LOG_INFO(g_log, "style %s = %s", key.c_str(), value.c_str());
    }
    return "ok " + key + "=" + value;
}

static bool editing() { return g_moving; }

static rty::app::Overlay g_anchor_lines;  ///< shows the anchor lines while the subtitle is dragged
static std::string g_anchor_drawn;        ///< the monitor and lines it was drawn for: a drag redraws only on a change
static const char* const PART_NAMES[] = {"start", "center", "end"};  ///< anchors::Part, for IPC

/// Windows' rectangle as rty::place's.
/// @param r The rectangle.
/// @return The same one.
static rty::place::Rect plain(const RECT& r) { return {(int)r.left, (int)r.top, (int)r.right, (int)r.bottom}; }

/// The monitors there are now.
/// @return At least one: with none reported, the size Windows gives for the main screen.
static std::vector<rty::place::Screen> screens() {
    std::vector<rty::place::Screen> all;
    EnumDisplayMonitors(
        nullptr, nullptr,
        [](HMONITOR mon, HDC, LPRECT, LPARAM lp) -> BOOL {
            MONITORINFOEXW mi{};
            mi.cbSize = sizeof mi;
            if (GetMonitorInfoW(mon, &mi))
                ((std::vector<rty::place::Screen>*)lp)
                    ->push_back({narrow(mi.szDevice), plain(mi.rcMonitor), plain(mi.rcWork),
                                 (mi.dwFlags & MONITORINFOF_PRIMARY) != 0});
            return TRUE;
        },
        (LPARAM)&all);
    if (all.empty()) {
        rty::place::Rect r{0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)};
        all.push_back({"", r, r, true});
    }
    return all;
}

/// The monitor a rectangle's center is on, or the nearest one.
/// @param r The rectangle, in screen pixels.
/// @return The monitor.
static rty::place::Screen monitor_of(const RECT& r) { return rty::place::screen_of(screens(), plain(r)); }

/// Shows a monitor's anchor lines below the subtitle, the ones it's on highlighted.
/// @param subtitle The subtitle window.
/// @param screen The monitor.
/// @param s The subtitle's anchors.
static void show_anchors(HWND subtitle, const rty::place::Screen& screen, const rty::place::Snap& s) {
    const rty::place::Rect& m = screen.area;
    int w = m.width(), h = m.height();
    double on_x = s.x.set ? s.x.line : -1, on_y = s.y.set ? s.y.line : -1;
    std::string key = screen.name + " " + std::to_string(on_x) + " " + std::to_string(on_y);
    if (key == g_anchor_drawn) return;
    g_anchor_lines.open({});
    rty::render::Image image = rty::render::draw_anchors(w, h, rty::anchors::lines(w, h), on_x, on_y);
    if (!g_anchor_lines.hwnd() || !image.bitmap) return;
    g_anchor_drawn = key;
    g_anchor_lines.show(image, {m.left, m.top}, subtitle);
}

/// Hides the anchor lines once a drag ends.
static void hide_anchors() {
    g_anchor_lines.hide();
    g_anchor_drawn.clear();
}

/// One step of a drag: the subtitle's center and edges snap to the anchor lines within SNAP_REACH, so it takes a pull
/// that far to leave one; the lines show meanwhile.
/// @param hwnd The subtitle window.
/// @param r Where the drag would put it; moved onto the lines it snaps to.
/// @param free True to not snap (Alt held).
static void drag(HWND hwnd, RECT& r, bool free) {
    rty::place::Screen screen = monitor_of(r);
    rty::place::Snap s{};
    if (!free) {
        s = rty::place::anchors_of(plain(r), screen.area, MulDiv(SNAP_REACH, (int)GetDpiForWindow(hwnd), 96));
        OffsetRect(&r, s.x.set ? s.x.delta : 0, s.y.set ? s.y.delta : 0);
    }
    show_anchors(hwnd, screen, s);
}

/// One step of a move, from where the mouse really is (greta, after 0.1.0's report that a snapped subtitle wouldn't
/// come off a line): Windows proposes the last, snapped place plus the mouse's small step, which lands within the
/// reach again; the place is taken from the cursor and the grab instead, then snapped, so pulling past the reach
/// always lets go, and the subtitle never drifts from the mouse.
/// @param hwnd The subtitle window.
/// @param r Windows' proposed place (only its size is used); gets the place.
/// @param cursor The cursor, in screen pixels.
/// @param free True to not snap (Alt held).
static void move_step(HWND hwnd, RECT& r, POINT cursor, bool free) {
    OffsetRect(&r, cursor.x - g_grab.x - r.left, cursor.y - g_grab.y - r.top);
    drag(hwnd, r, free);
}

/// A default that changed: the app saves every setting at its first start, so people who never touched it have the old
/// one in their settings.
struct MovedDefault {
    const char* key;   ///< in [listening]
    const char* from;  ///< the old default
    const char* to;    ///< the new one
};
/// Moves saved defaults to the new ones, once: a value set after that stays, also the old one.
/// @param settings The settings, [listening].
/// @param marker The key that says it was done.
/// @param moved The defaults.
static void move_defaults(rty::settings::Store& settings, const char* marker,
                          std::initializer_list<MovedDefault> moved) {
    if (settings.has("listening", marker)) return;
    for (auto& m : moved)
        if (settings.get("listening", m.key, "") == m.from) {
            settings.set("listening", m.key, m.to);
            LOG_INFO(g_log, "the saved %s was moved from %s to %s", m.key, m.from, m.to);
        }
    settings.set("listening", marker, "true");
}

/// Saves the subtitle's place to [subtitle] after a move or resize.
/// @param hwnd The subtitle window.
static void save_place(HWND hwnd) {
    RECT r;
    GetWindowRect(hwnd, &r);
    rty::place::save(*g_settings, screens(), plain(r), g_log);
}

// Centered under the subtitle, or above it when there's no room below on its screen.
static void place_move_bar(HWND hwnd) {
    if (!g_moving || !IsWindowVisible(hwnd)) {
        g_move_bar.hide();
        return;
    }
    const auto& p = g_window->colors();  // the window's colors, not the subtitle's: readable over any game
    auto rgba = [](COLORREF c) { return rty::color::Rgba{GetRValue(c), GetGValue(c), GetBValue(c), 255}; };
    rty::render::Image image = rty::render::draw_move_bar(
        {rgba(p.surface), rgba(p.border), rgba(p.text), rgba(p.muted), rgba(p.accent), rgba(p.accent_text)},
        g_style.scale, g_bar_done, g_bar_reset);
    if (!image.bitmap) return;
    RECT r;
    GetWindowRect(hwnd, &r);
    rty::place::Rect work = monitor_of(r).work;
    int gap = rty::app::px(8), x = (r.left + r.right - image.width) / 2, y = r.bottom + gap;
    if (y + image.height > work.bottom) y = r.top - gap - image.height;
    g_move_bar.show(image, {x, y});
}

/// Starts move mode: the subtitle takes drags and Enter or Esc; the bar shows Done and Reset. Untouched for
/// MOVE_IDLE_MS, it cancels.
/// @param hwnd The subtitle window.
/// @return False if the subtitle is hidden.
static bool start_moving(HWND hwnd) {
    if (!IsWindowVisible(hwnd)) return false;
    if (!g_moving) {
        GetWindowRect(hwnd, &g_move_from);
        g_moving = true;
        LOG_INFO(g_log, "move mode");
        // The subtitle is never activated (a game keeps the focus), so Esc and Enter come as hotkeys, only for now.
        // Another app may hold them: then only Done, Reset and the idle time-out end move mode.
        g_move_keys = RegisterHotKey(hwnd, MOVE_ESC_HOTKEY, MOD_NOREPEAT, VK_ESCAPE);
        g_move_keys = RegisterHotKey(hwnd, MOVE_ENTER_HOTKEY, MOD_NOREPEAT, VK_RETURN) && g_move_keys;
        if (!g_move_keys) LOG_WARN(g_log, "move mode: Esc or Enter is taken by another app");
    }
    SetTimer(hwnd, MOVE_IDLE_TIMER, MOVE_IDLE_MS, nullptr);
    g_row_up = false;  // the buttons give way to the move bar
    g_hot = -1;
    set_through(hwnd, false);  // the box takes the mouse
    relayout(hwnd);            // the frame, the hint, the bar
    return true;
}

/// Move mode was used (a drag, a resize, Reset): its idle time-out starts again.
/// @param hwnd The subtitle window.
static void touched_moving(HWND hwnd) {
    if (g_moving) SetTimer(hwnd, MOVE_IDLE_TIMER, MOVE_IDLE_MS, nullptr);
}

/// Ends move mode.
/// @param hwnd The subtitle window.
/// @param keep True (Done, Enter) to keep the new place; false (Esc) to put it back where move mode began.
static void stop_moving(HWND hwnd, bool keep) {
    if (!g_moving) return;
    RECT r;
    GetWindowRect(hwnd, &r);
    if (!keep)
        SetWindowPos(hwnd, nullptr, g_move_from.left, g_move_from.top, g_move_from.right - g_move_from.left,
                     r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE);
    g_moving = false;
    UnregisterHotKey(hwnd, MOVE_ESC_HOTKEY);
    UnregisterHotKey(hwnd, MOVE_ENTER_HOTKEY);
    g_move_keys = false;
    KillTimer(hwnd, MOVE_IDLE_TIMER);
    set_through(hwnd, true);  // clicks go to the game again
    g_hover = false;          // the buttons come back after a new rest
    hide_anchors();
    save_place(hwnd);
    relayout(hwnd);
    LOG_INFO(g_log, "move mode ended: %s", keep ? "done" : "cancelled");
}

/// Puts the subtitle back at its first place (rty::place::first()). In move mode Done keeps it and Esc undoes it;
/// otherwise (the Subtitles page's Reset) it's saved at once.
/// @param hwnd The subtitle window.
static void reset_place(HWND hwnd) {
    rty::place::Rect d = rty::place::first(screens(), rty::app::px(DEFAULT_HEIGHT));
    RECT r;
    GetWindowRect(hwnd, &r);
    SetWindowPos(hwnd, nullptr, d.left, d.top, d.width(), r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE);
    if (!g_moving) save_place(hwnd);
    touched_moving(hwnd);
    LOG_INFO(g_log, "subtitle back at its first place");
}

/// The subtitle's box on the screen: it hugs the text, centered in the window (#106); before the first drawing, the
/// window.
/// @param hwnd The subtitle window.
/// @return The box's rectangle, in screen pixels.
static RECT box_rect(HWND hwnd) {
    RECT r;
    GetWindowRect(hwnd, &r);
    if (g_image.box_right > g_image.box_left && g_image.width == r.right - r.left)
        r = {r.left + g_image.box_left, r.top, r.left + g_image.box_right, r.bottom};
    return r;
}

/// The buttons' row on the screen (greta): just right of the box, top-aligned, 8 px from it; left of it if that
/// would cross the monitor's right edge. So it never covers the text nor meets the pill above. While the subtitle is
/// hidden, only the eye's spot: where the eye was.
/// @param hwnd The subtitle window.
/// @return The row's rectangle, in screen pixels.
static RECT row_rect(HWND hwnd) {
    RECT box = box_rect(hwnd);
    int size = rty::app::px(rty::render::BUTTON_SIZE), gap = rty::app::px(rty::render::BUTTON_GAP),
        away = rty::app::px(8), width = BUTTON_COUNT * (size + gap) - gap;
    RECT row{box.right + away, box.top, box.right + away + width, box.top + size};
    if (row.right > monitor_of(box).area.right) OffsetRect(&row, box.left - away - row.right, 0);
    if (!IsWindowVisible(hwnd)) row.left = row.right - size;  // the eye is the last
    return row;
}

/// The button at a screen point.
/// @param hwnd The subtitle window.
/// @param pt The point, in screen pixels.
/// @return BUTTON_MOVE, BUTTON_SETTINGS or BUTTON_EYE; -1 for none (or a gap between two).
static int button_at(HWND hwnd, POINT pt) {
    RECT row = row_rect(hwnd);
    if (!PtInRect(&row, pt)) return -1;
    int size = rty::app::px(rty::render::BUTTON_SIZE), step = size + rty::app::px(rty::render::BUTTON_GAP);
    int i = (pt.x - row.left) / step;
    if ((pt.x - row.left) % step >= size) return -1;
    return IsWindowVisible(hwnd) ? i : BUTTON_EYE;
}

/// Whether the row and a button have finished fading in: only then does a click on it count (greta: no accidental
/// move).
/// @param i The button.
/// @return True if button i shows in full.
static bool shown_in_full(int i) { return g_row_up && i >= 0 && g_row_alpha >= 1 && g_hot_alpha[i] >= 1; }

/// One step of the fades: the row in (or out), each button toward the one under the cursor (or not). Instant with
/// Windows' animations off.
/// @return True while something still moves.
static bool fade_step() {
    BOOL animate = TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animate, 0);
    float target = g_row_up ? 1 : 0;
    bool moving = false;
    auto toward = [&](float& v, float t, float up_ms, float down_ms, float span) {
        if (!animate) v = t;
        v = v < t ? std::min(t, v + span * ROW_FADE_MS / up_ms) : std::max(t, v - span * ROW_FADE_MS / down_ms);
        moving |= v != t;
    };
    toward(g_row_alpha, target, 150, 200, 1);  // in over 150 ms, out over 200 ms
    for (int i = 0; i < BUTTON_COUNT; ++i) toward(g_hot_alpha[i], i == g_hot && g_row_up ? 1 : 0, 100, 100, 1);
    return moving;
}

/// Steps the fades now and, while they move, on ROW_FADE_TIMER.
/// @param hwnd The subtitle window.
static void fade(HWND hwnd) {
    if (fade_step())
        SetTimer(hwnd, ROW_FADE_TIMER, ROW_FADE_MS, nullptr);
    else
        KillTimer(hwnd, ROW_FADE_TIMER);
    draw_row(hwnd);
}

static void draw_row(HWND hwnd) {
    bool hidden = !IsWindowVisible(hwnd), hc = rty::app::high_contrast();
    std::vector<wchar_t> glyphs;
    std::vector<float> alpha, hot;
    for (int i = hidden ? BUTTON_EYE : 0; i < BUTTON_COUNT; ++i) {
        // Segoe Fluent Icons / MDL2 Assets: Move, Settings, View (Hide when hidden: a click shows them again).
        glyphs.push_back(i == BUTTON_MOVE ? 0xE7C2 : i == BUTTON_SETTINGS ? 0xE713 : hidden ? 0xED1A : 0xE890);
        alpha.push_back(std::max(g_row_alpha, g_hot_alpha[i]));
        hot.push_back(g_hot_alpha[i]);
    }
    bool any = false;
    for (float a : alpha) any |= a > 0;
    if (!g_row.hwnd() || !g_window || !any || g_moving) {
        g_row.hide();
        return;
    }
    auto sys = [](int c) {
        COLORREF v = GetSysColor(c);
        return rty::color::Rgba{GetRValue(v), GetGValue(v), GetBValue(v), 255};
    };
    // Ada: a solid plate in the box's color, at least as strong as the default box (78 %), so the buttons stay
    // visible with no box or a see-through one; only the icon dims; a line in the text color marks the hot one.
    rty::color::Rgba plate = g_style.background_color;
    plate.a = std::max<uint8_t>(plate.a, 200);
    rty::render::ButtonsLook look =
        hc ? rty::render::ButtonsLook{sys(COLOR_WINDOWTEXT),    sys(COLOR_WINDOW), sys(COLOR_HIGHLIGHT),
                                      sys(COLOR_HIGHLIGHTTEXT), {0, 0, 0, 0},      1}
           : rty::render::ButtonsLook{g_style.text_color, plate, {0, 0, 0, 0}, g_style.text_color, g_style.text_color};
    look.icon_font = g_window->fonts().icon_face;
    look.scale = rty::app::px(100) / 100.0f;
    rty::render::Image image = rty::render::draw_buttons(glyphs, alpha, hot, look);
    if (!image.bitmap) return;
    RECT row = row_rect(hwnd);
    g_row.show(image, {row.left, row.top});
    // The tooltips follow the buttons: one per button, in the row's pixels.
    static const wchar_t* const TIPS[] = {L"Move or resize the subtitles", L"Open settings", L"Hide subtitles"};
    int size = rty::app::px(rty::render::BUTTON_SIZE), step = size + rty::app::px(rty::render::BUTTON_GAP);
    for (int i = 0; i < BUTTON_COUNT; ++i) {
        int slot = hidden ? (i == BUTTON_EYE ? 0 : -1) : i;
        TTTOOLINFOW tool{sizeof tool, TTF_SUBCLASS, g_row.hwnd(), (UINT_PTR)i + 1};
        tool.rect = slot < 0 ? RECT{} : RECT{slot * step, 0, slot * step + size, size};
        tool.lpszText = (LPWSTR)(i == BUTTON_EYE && hidden ? L"Show subtitles" : TIPS[i]);
        SendMessageW(g_row_tip, TTM_SETTOOLINFOW, 0, (LPARAM)&tool);
    }
}

/// The mouse is over the subtitle (or the eye's spot while it's hidden): the buttons show once it has stayed
/// ROW_HOVER_MS. In move mode only the frame's highlight.
/// @param hwnd The subtitle window.
static void pointer_over(HWND hwnd) {
    if (g_hover) return;
    g_hover = true;
    if (!editing()) SetTimer(hwnd, ROW_HOVER_TIMER, ROW_HOVER_MS, nullptr);
    if (editing()) relayout(hwnd);  // the highlight
}

/// The mouse left the subtitle: the buttons fade out.
/// @param hwnd The subtitle window.
static void pointer_gone(HWND hwnd) {
    g_hover = false;
    g_pressed = -1;
    KillTimer(hwnd, ROW_HOVER_TIMER);
    if (editing()) relayout(hwnd);
    if (!g_row_up) return;
    g_row_up = false;
    fade(hwnd);
}

/// Follows the cursor (POINTER_TIMER): hover, the button under it, and click-through. The subtitle takes the mouse
/// only in move mode, the buttons only while shown in full under the cursor; everything else goes to the game. A
/// hidden cursor (a game that hides or captures it) counts as away.
/// @param hwnd The subtitle window.
static void follow_pointer(HWND hwnd) {
    CURSORINFO ci{sizeof ci};
    bool cursor = GetCursorInfo(&ci) && (ci.flags & CURSOR_SHOWING);
    POINT pt = ci.ptScreenPos;
    RECT box = box_rect(hwnd), row = row_rect(hwnd), zone;
    UnionRect(&zone, &box, &row);  // the box, the row and the gap between: going for a button keeps them up
    bool over = g_hover_ipc || (cursor && PtInRect(IsWindowVisible(hwnd) ? &zone : &row, pt));
    int hot = g_hover_ipc ? g_hot_ipc : cursor ? button_at(hwnd, pt) : -1;
    if (over)
        pointer_over(hwnd);
    else if (g_hover)
        pointer_gone(hwnd);
    if (!g_row_up) hot = -1;
    if (hot != g_hot) {
        g_hot = hot;
        fade(hwnd);
    }
    set_through(hwnd, !editing());
    g_row.set_through(!(cursor && g_hot >= 0 && button_at(hwnd, pt) == g_hot && shown_in_full(g_hot)));
}

/// A button's click: Move starts move mode, Settings opens the settings window, the eye hides or shows the
/// subtitles (the tray's "Subtitles on screen", its shortcut: one setting).
/// @param hwnd The subtitle window.
/// @param i The button.
static void click_button(HWND hwnd, int i) {
    LOG_INFO(g_log, "subtitle button %s", BUTTON_NAMES[i]);
    if (i == BUTTON_MOVE) start_moving(hwnd);
    if (i == BUTTON_SETTINGS) g_window->set_visible(true);
    if (i == BUTTON_EYE) run_shortcut("subtitle");
}

/// A press on a button: it counts only on a button shown in full (not a dimmed one, not mid-fade).
/// @param i The button, or -1.
/// @return True if it counts.
static bool press_button(int i) {
    g_pressed = i >= 0 && i == g_hot && shown_in_full(i) ? i : -1;
    return g_pressed >= 0;
}

/// A release: on the button that was pressed, it clicks; anywhere else (a drag off it) nothing.
/// @param hwnd The subtitle window.
/// @param i The button under it, or -1.
/// @return True if it clicked.
static bool release_button(HWND hwnd, int i) {
    bool click = g_pressed >= 0 && i == g_pressed;
    g_pressed = -1;
    if (click) click_button(hwnd, i);
    return click;
}

/// The subtitle and its buttons as they sit on screen, over a plain scene with 16 px around them (IPC `screenshot
/// inplace`, for review): each window is its own layered image, so no single window's screenshot shows both.
/// @param hwnd The subtitle window.
/// @return An opaque DIB the caller deletes; nullptr if it can't be made.
static HBITMAP in_place(HWND hwnd) {
    struct Layer {
        HWND w;
        const rty::render::Image& image;
    };
    const Layer layers[] = {{hwnd, g_image}, {g_row.hwnd(), g_row.picture()}};
    RECT all{}, r;
    for (auto& l : layers)
        if (l.w && IsWindowVisible(l.w) && l.image.bitmap && GetWindowRect(l.w, &r)) UnionRect(&all, &all, &r);
    if (IsRectEmpty(&all)) all = row_rect(hwnd);  // hidden, nothing up: the eye's spot
    int pad = rty::app::px(16), width = all.right - all.left + 2 * pad, height = all.bottom - all.top + 2 * pad;
    BITMAPINFO bi{};
    bi.bmiHeader = {sizeof(BITMAPINFOHEADER), width, -height, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
    void* bits = nullptr;
    HBITMAP out = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!out) return nullptr;
    auto* px = (uint32_t*)bits;
    std::fill(px, px + (size_t)width * height, 0xFF4A6A5Au);  // a plain green-grey scene
    for (auto& l : layers) {
        DIBSECTION dib;
        if (!l.w || !IsWindowVisible(l.w) || !l.image.bitmap || !GetObject(l.image.bitmap, sizeof dib, &dib)) continue;
        GetWindowRect(l.w, &r);
        const auto* src = (const uint32_t*)dib.dsBm.bmBits;
        for (int y = 0; y < l.image.height; ++y)
            for (int x = 0; x < l.image.width; ++x) {  // premultiplied "over"
                uint32_t s = src[y * l.image.width + x],
                         &d = px[(r.top - all.top + pad + y) * width + (r.left - all.left + pad + x)];
                uint32_t keep = 255 - (s >> 24), o = 0xFF000000u;
                for (int c = 0; c < 24; c += 8)
                    o |= std::min(255u, ((s >> c) & 255) + ((d >> c) & 255) * keep / 255) << c;
                d = o;
            }
    }
    return out;
}

/// The button an IPC command names.
/// @param name move, settings or eye.
/// @return The button; -1 for none.
static int button_named(const std::string& name) {
    for (int i = 0; i < BUTTON_COUNT; ++i)
        if (name == BUTTON_NAMES[i]) return i;
    return -1;
}

/// `subtitle`: its place, whether it's in edit mode, its buttons. `subtitle place <x> <y> <width>`: moves it as a drag
/// does (and saves). `subtitle hit <x> <y>`: what a mouse press at that screen point would grab (`through`: the game
/// below). `subtitle under <x> <y>`: the class of the window a click there reaches (`other:<class>` for another
/// program's). `subtitle hover [<button>]` and `subtitle leave`: as if the mouse came over the subtitle (on a button)
/// or left it. `subtitle click|press|release <button>`: a click on a button, or its two halves. `subtitle tip
/// <button>`: its tooltip. `subtitle drag <x> <y> [free]`: a drag's step that would put its top left there (snapping
/// unless free, as with Alt held); `subtitle drop`: the drag ends (saves). The reply reports the anchors it's on:
/// `<line>:<part>` or `free`.
/// @param hwnd The subtitle window.
/// @param arg Empty, `place <x> <y> <width>`, `hit <x> <y>`, `under <x> <y>`, `hover [<button>]`, `leave`,
/// `click|press|release <button>`, `tip <button>`, `idle`,
/// `drag <x> <y> [free]` or `drop`.
/// @return The IPC reply.
static std::string subtitle_command(HWND hwnd, const std::string& arg) {
    long x, y, w;
    if (std::sscanf(arg.c_str(), "place %ld %ld %ld", &x, &y, &w) == 3) {
        if (w < rty::app::px(MIN_WIDTH)) return "err width under " + std::to_string(MIN_WIDTH);
        RECT r;
        GetWindowRect(hwnd, &r);
        SetWindowPos(hwnd, nullptr, x, y, w, r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE);
        save_place(hwnd);
    } else if (std::sscanf(arg.c_str(), "hit %ld %ld", &x, &y) == 2) {
        int b = button_at(hwnd, {x, y});
        if (b >= 0 && b == g_hot && shown_in_full(b)) return std::string("ok ") + BUTTON_NAMES[b];
        RECT box;
        GetWindowRect(hwnd, &box);
        if (!editing() && (PtInRect(&box, {x, y}) || b >= 0)) return "ok through";  // a click goes to the game
        LRESULT hit = SendMessageW(hwnd, WM_NCHITTEST, 0, MAKELPARAM(x, y));
        return std::string("ok ") + (hit == HTCAPTION ? "move"
                                     : hit == HTLEFT  ? "left"
                                     : hit == HTRIGHT ? "right"
                                                      : "none");
    } else if (std::sscanf(arg.c_str(), "under %ld %ld", &x, &y) == 2) {
        follow_pointer(hwnd);  // the styles as the cursor has them now
        wchar_t name[64] = L"";
        HWND w = WindowFromPoint({x, y}), root = w ? GetAncestor(w, GA_ROOT) : nullptr;
        GetClassNameW(root, name, (int)std::size(name));
        DWORD pid = 0;
        GetWindowThreadProcessId(root, &pid);
        // another program's window, e.g. another copy of R-TP0 under it (parallel test runs)
        return std::string("ok ") + (root && pid != GetCurrentProcessId() ? "other:" : "") + narrow(name);
    } else if (arg.rfind("click ", 0) == 0 || arg.rfind("press ", 0) == 0 || arg.rfind("release ", 0) == 0) {
        std::string what = arg.substr(0, arg.find(' '));
        int b = button_named(arg.substr(arg.find(' ') + 1));
        if (b < 0) return "err no button " + arg.substr(arg.find(' ') + 1) + " (move, settings, eye)";
        bool pressed = what != "release" && press_button(b);
        if (what == "press") return pressed ? "ok pressed" : "ok ignored";
        return release_button(hwnd, b) ? "ok clicked" : "ok ignored";
    } else if (arg == "idle") {  // as if move mode had been left untouched MOVE_IDLE_MS
        if (g_moving) SendMessageW(hwnd, WM_TIMER, MOVE_IDLE_TIMER, 0);
    } else if (std::sscanf(arg.c_str(), "drag %ld %ld", &x, &y) == 2) {
        // As the mouse would: held at its top left; Windows' proposal is where it is now (snapped or not).
        RECT r;
        GetWindowRect(hwnd, &r);
        g_grab = {0, 0};
        move_step(hwnd, r, {x, y}, arg.size() > 5 && arg.substr(arg.size() - 5) == " free");
        SetWindowPos(hwnd, nullptr, r.left, r.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        touched_moving(hwnd);
    } else if (arg == "drop") {
        hide_anchors();
        save_place(hwnd);
    } else if (arg == "hover" || arg.rfind("hover ", 0) == 0) {
        g_hot_ipc = arg == "hover" ? -1 : button_named(arg.substr(6));
        if (arg != "hover" && g_hot_ipc < 0) return "err no button " + arg.substr(6) + " (move, settings, eye)";
        g_hover_ipc = true;
        follow_pointer(hwnd);
    } else if (arg == "leave") {
        g_hover_ipc = false;
        g_hot_ipc = -1;
        pointer_gone(hwnd);
        follow_pointer(hwnd);
    } else if (arg.rfind("tip ", 0) == 0) {
        int b = button_named(arg.substr(4));
        if (b < 0) return "err no button " + arg.substr(4) + " (move, settings, eye)";
        wchar_t text[128] = L"";
        TTTOOLINFOW tool{sizeof tool, 0, g_row.hwnd(), (UINT_PTR)b + 1};
        tool.lpszText = text;
        SendMessageW(g_row_tip, TTM_GETTEXTW, std::size(text), (LPARAM)&tool);
        return "ok " + narrow(text);
    } else if (arg == "move") {
        if (!start_moving(hwnd)) return "err the subtitle is hidden";
    } else if (arg == "done" || arg == "cancel") {
        stop_moving(hwnd, arg == "done");
    } else if (arg == "reset") {
        reset_place(hwnd);
    } else if (arg == "key enter" || arg == "key esc") {  // as Windows sends them: the hotkeys move mode holds
        SendMessageW(hwnd, WM_HOTKEY, arg == "key enter" ? MOVE_ENTER_HOTKEY : MOVE_ESC_HOTKEY, 0);
    } else if (!arg.empty()) {
        return rty::app::commands::USAGE;
    }
    RECT r;
    GetWindowRect(hwnd, &r);
    char out[256];
    LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    bool no_activate = (ex & WS_EX_NOACTIVATE) && SendMessageW(hwnd, WM_MOUSEACTIVATE, 0, 0) == MA_NOACTIVATE;
    std::snprintf(out, sizeof out,
                  "ok x=%ld y=%ld width=%ld height=%ld editing=%d highlight=%d buttons=%s hot=%s side=%s "
                  "through=%d noactivate=%d box=%d-%d keys=%d",
                  r.left, r.top, r.right - r.left, r.bottom - r.top, editing() ? 1 : 0, editing() && g_hover ? 1 : 0,
                  !g_row_up          ? "hidden"
                  : g_row_alpha >= 1 ? "shown"
                                     : "fading",
                  g_hot >= 0 ? BUTTON_NAMES[g_hot] : "-",
                  row_rect(hwnd).left >= box_rect(hwnd).right ? "right" : "left", ex & WS_EX_TRANSPARENT ? 1 : 0,
                  no_activate ? 1 : 0, g_image.box_left, g_image.box_right, g_move_keys ? 1 : 0);
    rty::place::Snap s = rty::place::anchors_of(plain(r), monitor_of(r).area, 0);
    auto name = [](const rty::anchors::Anchor& a) {
        return a.set ? std::to_string(a.line).substr(0, 6) + ":" + PART_NAMES[(int)a.part] : std::string("free");
    };
    return out + (" anchor_x=" + name(s.x) + " anchor_y=" + name(s.y));
}

/// The tray's state now: whether R-TP0 listens, the newest problem not fixed, an update (#115).
/// @return It.
static rty::app::TrayStatus tray_state() {
    return rty::app::tray_status(g_input.listen, rty::app::newest_warning(), rty::app::update_available());
}

/// Puts the tray's state on the icon: its badge (error > warning > update, until the cause is fixed) and tooltip.
/// @return The state.
static rty::app::TrayStatus refresh_tray() {
    rty::app::TrayStatus s = tray_state();
    if (!g_tray) return s;
    using rty::app::Badge;
    g_tray->set_tip(s.tip);
    g_tray->set_icon(s.badge == Badge::Error     ? RTY_IDI_TRAY_ERROR
                     : s.badge == Badge::Warning ? RTY_IDI_TRAY_WARNING
                     : s.badge == Badge::Update  ? RTY_IDI_TRAY_UPDATE
                                                 : RTY_IDI_APP);
    return s;
}

/// A settings page's value, through the settings window (as IPC `plugin-setting` reads it).
/// @param page The page ("input", "listening", a plugin's name).
/// @param key The key.
/// @param value Gets the value.
/// @return False if there's no such page or key.
static bool page_value(const std::string& page, const std::string& key, std::string& value) {
    std::string reply = g_window->plugin_setting(page + " " + key), head = "ok " + key + "=";
    if (reply.rfind(head, 0) != 0) return false;
    value = reply.substr(head.size());
    return true;
}

/// Applies a setup picked from the tray. One that hides the subtitle says so in a notification, so the subtitle
/// vanishing doesn't look like a crash.
/// @param id The setup.
static void tray_setup(const std::string& id) {
    std::string why, folder, saving;
    if (!rty::app::apply_setup(id, why)) LOG_WARN(g_log, "Setup %s: not all set: %s", id.c_str(), why.c_str());
    const auto* on_screen = g_router->find("on-screen");
    if (on_screen && on_screen->running) return;
    std::wstring name;
    for (auto& s : rty::app::setups())
        if (s.id == id) name = widen(s.name);
    bool saved = page_value("transcriber", "recording", saving) && saving == "true" &&
                 page_value("transcriber", "folder", folder);
    g_tray->balloon(saved ? rty::lang::text("tray.note_setup_saved", {{"setup", name}, {"folder", widen(folder)}})
                          : rty::lang::text("tray.note_setup_hidden", {{"setup", name}}));
}

/// The tray menu, as it is now (issue #54's design; entries that would do nothing yet aren't there).
/// @return Its entries.
static std::vector<rty::app::TrayItem> tray_menu() {
    using rty::lang::text;
    std::vector<rty::app::TrayItem> items;
    rty::app::TrayStatus state = refresh_tray();  // the problem first, then an update; each opens where it's fixed
    if (!state.problem.empty()) items.push_back({"problem", state.problem});
    if (!state.update.empty()) items.push_back({"update", state.update});
    if (!items.empty()) items.push_back({});
    items.push_back({"listen", text(g_input.listen ? "tray.stop_listening" : "tray.start_listening"),
                     widen(g_settings->get("shortcuts", "listen", default_keys("listen")))});
    const auto* on_screen = g_router ? g_router->find("on-screen") : nullptr;
    items.push_back({"subtitle", text("tray.subtitles"), L"", on_screen && on_screen->running});
    items.push_back({"move", text("tray.move_subtitles")});
    rty::app::TrayItem setup{"setup", text("tray.setup")};
    std::string current = rty::app::current_setup();
    for (auto& s : rty::app::setups()) {
        bool custom = s.id == rty::app::CUSTOM_SETUP;
        if (custom) setup.sub.push_back({});
        rty::app::TrayItem it{"setup:" + s.id, custom ? text("tray.setup_custom") : widen(s.name), L"",
                              s.id == current};
        it.radio = true;
        it.grayed = custom;  // only where you are: picking it would change nothing
        setup.sub.push_back(it);
    }
    items.push_back(setup);
    items.push_back({});
    items.push_back({"settings", text("tray.settings"), L"", false, true});
    if (g_debug_window) items.push_back({"debug", text("tray.debug")});
    items.push_back({});
    items.push_back({"report", text("tray.report")});
    items.push_back({"quit", text("tray.quit")});
    return items;
}

/// Does what a tray menu entry says.
/// @param hwnd The subtitle window.
/// @param id The entry's id.
/// @return False if there is no such entry now.
static bool tray_pick(HWND hwnd, const std::string& id) {
    if (id == "listen" || id == "subtitle")
        run_shortcut(id);
    else if (id == "move")
        start_moving(hwnd);
    else if (id == "settings")
        g_window->set_visible(true);
    else if (id == "problem" || id == "update") {  // Home's bar for the problem; About and help for the update
        g_window->select_page(id == "problem" ? rty::app::page_id::HOME : rty::app::page_id::ABOUT);
        g_window->set_visible(true);
    } else if (id == "debug" && g_debug_window)
        g_debug_window->set_visible(true);
    else if (id.rfind("setup:", 0) == 0 && id != std::string("setup:") + rty::app::CUSTOM_SETUP)
        tray_setup(id.substr(6));
    else if (id == "report" && g_report)
        g_report->show(nullptr);
    else if (id == "quit")
        SetTimer(hwnd, QUIT_TIMER, 0, nullptr);  // same path as `quit`; not while the menu's call is on the stack
    else
        return false;
    return true;
}

/// IPC `tray ...`: the tray icon as the user would use it.
/// @param hwnd The subtitle window.
/// @param arg "" (its tooltip, badge and last notification), `menu` (the entries), `menu <id>` (picks one), `menu
/// open`, `menu close` (the real menu, for screenshots), `open` (a double-click), `update <version>|none` (as #115
/// would tell it), `icon <path.png>` (saves the icon as it shows).
/// @return The IPC reply.
static std::string tray_command(HWND hwnd, const std::string& arg) {
    if (arg.empty()) {
        static const char* const BADGES[] = {"none", "update", "warning", "error"};
        rty::app::TrayStatus s = refresh_tray();
        return std::string("ok badge=") + BADGES[(int)s.badge] + " tip=" + narrow(g_tray->tip()) +
               " balloon=" + narrow(g_tray->last_balloon());
    }
    if (arg.rfind("update ", 0) == 0) {
        rty::app::set_update_available(arg == "update none" ? L"" : widen(arg.substr(7)));
        refresh_tray();
        return "ok";
    }
    if (arg.rfind("icon ", 0) == 0) {  // the icon as the taskbar shows it, at the small icon size
        int size = GetSystemMetrics(SM_CXSMICON);
        BITMAPINFO bi{};
        bi.bmiHeader = {sizeof(BITMAPINFOHEADER), size, -size, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
        void* bits = nullptr;
        HBITMAP bmp = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        HDC dc = CreateCompatibleDC(nullptr);
        HGDIOBJ old = SelectObject(dc, bmp);
        DrawIconEx(dc, 0, 0, g_tray->icon(), size, size, 0, nullptr, DI_NORMAL);  // keeps its alpha
        SelectObject(dc, old);
        DeleteDC(dc);
        bool saved = bmp && rty::save_dib_png(bmp, widen(arg.substr(5)));
        DeleteObject(bmp);
        return saved ? "ok" : "err can't save the icon";
    }
    if (arg == "open") {
        g_tray->on_open();
        return "ok";
    }
    // `-` a separator, `[x]` checked, `(o)` the dot of a choice, `*...*` the default, `~...~` greyed out,
    // `Name > [a, b]` a submenu.
    std::function<std::string(const std::vector<rty::app::TrayItem>&, const char*)> list =
        [&](const std::vector<rty::app::TrayItem>& items, const char* sep) {
            std::string out;
            for (auto& it : items) {
                std::string text = it.id.empty() ? "-" : narrow(it.text);
                if (it.checked) text = (it.radio ? "(o) " : "[x] ") + text;
                if (it.bold) text = "*" + text + "*";
                if (it.grayed) text = "~" + text + "~";
                if (!it.shortcut.empty()) text += " (" + narrow(it.shortcut) + ")";
                if (!it.sub.empty()) text += " > [" + list(it.sub, ", ") + "]";
                out += (out.empty() ? "" : sep) + text;
            }
            return out;
        };
    if (arg == "menu") return "ok " + list(tray_menu(), " | ");
    if (arg == "menu open") return PostMessageW(hwnd, WM_TRAY_MENU, 0, 0), "ok";
    if (arg == "menu close") return EndMenu() ? "ok" : "err no menu open";
    if (arg.rfind("menu ", 0) == 0) {
        std::string id = arg.substr(5);
        std::vector<rty::app::TrayItem> all = tray_menu();
        for (size_t i = 0; i < all.size(); ++i) {  // submenus' entries too; a submenu itself can't be picked
            rty::app::TrayItem it = all[i];        // a copy: the insert moves the vector
            all.insert(all.end(), it.sub.begin(), it.sub.end());
            if (!it.id.empty() && it.id == id && it.sub.empty() && !it.grayed)
                return tray_pick(hwnd, id) ? "ok" : "err";
        }
        return "err no tray menu entry " + id;
    }
    return rty::app::commands::USAGE;
}

/// Handles one IPC command on the UI thread.
/// @param hwnd The subtitle window.
/// @param line The command line, without the token.
/// @return The reply line.
static std::string handle_command(HWND hwnd, const std::string& line) {
    size_t sp = line.find(' ');
    std::string name = line.substr(0, sp);
    std::string arg = sp == std::string::npos ? "" : line.substr(sp + 1);

    if (name == "shell") {  // what the settings window was made with: fonts and frame (Windows 11 or 10 paths)
        const auto& f = g_window->fonts();
        return "ok text_font=" + narrow(f.text_face) + " | icon_font=" + narrow(f.icon_face) +
               " | frame=" + (rty::app::frame_is_mica() ? "mica" : "flat");
    }
    if (name == "settings") {  // no argument: toggle, like Ctrl+Alt+U; close: as the window's close button
        if (arg != "" && arg != "show" && arg != "hide" && arg != "close")
            return "err usage: settings [show|hide|close]";
        if (arg == "close")
            SendMessageW(g_window->hwnd(), WM_CLOSE, 0, 0);
        else
            g_window->set_visible(arg == "" ? !g_window->visible() : arg == "show");
        return std::string("ok settings=") + (g_window->visible() ? "visible" : "hidden") +
               " cues=" + (g_window->focus_cues() ? "shown" : "hidden");
    }
    if (name == "settings-key") {  // `settings-key <down|up|tab>`: a key press in the settings window
        UINT vk = arg == "down"     ? VK_DOWN
                  : arg == "up"     ? VK_UP
                  : arg == "tab"    ? VK_TAB
                  : arg == "esc"    ? VK_ESCAPE
                  : arg == "back"   ? VK_BACK
                  : arg == "enter"  ? VK_RETURN
                  : arg == "ctrl+f" ? 'F'
                  : arg == "ctrl+e" ? 'E'
                                    : 0;
        if (!vk) return "err usage: settings-key <down|up|tab|esc|back|enter|ctrl+f|ctrl+e>";
        g_window->press(vk, arg.rfind("ctrl+", 0) == 0);
        return "ok";
    }
    if (name == "settings-focus") {  // the control the keyboard is in: its text, the name screen readers say
        wchar_t text[256] = L"";
        GetWindowTextW(GetFocus(), text, 256);
        return "ok focus=" + narrow(text);
    }
    if (name == "debug") {  // the debug window; no argument: toggle
        if (!g_debug_window) return "err no debug window: start R-TP0 with --debug";
        if (arg != "" && arg != "show" && arg != "hide") return "err usage: debug [show|hide]";
        g_debug_window->set_visible(arg == "" ? !g_debug_window->visible() : arg == "show");
        return std::string("ok debug=") + (g_debug_window->visible() ? "visible" : "hidden");
    }
    if (name == "settings-page") {  // no argument: the page shown; next/prev: Ctrl+Tab; back: ←; up: the path's link
        if (arg == "list") {
            std::string out = "ok";
            for (auto& n : g_window->page_ids()) out += (out == "ok" ? " " : " | ") + n;
            return out;
        }
        if (arg == "path") return "ok " + g_window->page_heading();
        if (arg == "back") {
            if (!g_window->back()) return "err no page to go back to";
        } else if (arg == "up") {
            if (!g_window->up()) return "err this page has no parent";
        } else if (arg == "next" || arg == "prev")
            g_window->step_page(arg == "next" ? 1 : -1);
        else if (!arg.empty() && !g_window->select_page(arg))
            return "err unknown page: " + arg;
        return "ok page=" + g_window->page();
    }
    if (name == "screenshot") {  // `screenshot <subtitle|settings|...|firstrun> <png path, as Windows sees it>`
        size_t sp2 = arg.find(' ');
        std::string which = arg.substr(0, sp2);
        if (which == "inplace" && sp2 != std::string::npos) {  // the subtitle and its buttons as they sit on screen
            HBITMAP bmp = in_place(hwnd);
            bool saved = bmp && rty::save_dib_png(bmp, widen(arg.substr(sp2 + 1)));
            DeleteObject(bmp);
            return saved ? "ok" : "err can't save the subtitle in place";
        }
        if (which == "preview" && sp2 != std::string::npos) {  // the Subtitles page's preview, as #79 shows it
            HBITMAP bmp = g_window->preview(rty::app::px(560), rty::app::px(200));
            bool saved = bmp && rty::save_dib_png(bmp, widen(arg.substr(sp2 + 1)));
            DeleteObject(bmp);
            return saved ? "ok" : "err can't save the preview";
        }
        const rty::app::Overlay* overlay = which == "anchors"   ? &g_anchor_lines
                                           : which == "pill"    ? &g_pill_overlay
                                           : which == "buttons" ? &g_row
                                           : which == "movebar" ? &g_move_bar
                                                                : nullptr;
        HWND target = overlay               ? overlay->hwnd()
                      : which == "subtitle" ? hwnd
                      : which == "settings" ? g_window->hwnd()
                      : which == "debug"    ? (g_debug_window ? g_debug_window->hwnd() : nullptr)
                      : which == "picker"   ? g_window->picker_hwnd()
                      : which == "menu"     ? FindWindowW(L"#32768", nullptr)  // an open popup menu
                      : which == "firstrun" ? (g_first_run ? g_first_run->hwnd() : nullptr)
                      : which == "report"   ? (g_report ? g_report->hwnd() : nullptr)
                                            : nullptr;
        if (!target || sp2 == std::string::npos)
            return "err usage: screenshot "
                   "<subtitle|settings|debug|picker|anchors|pill|menu|buttons|preview|firstrun|movebar|report> "
                   "<path.png>";
        if (!IsWindowVisible(target)) return "err the " + which + " window is hidden";
        std::wstring path = widen(arg.substr(sp2 + 1));
        // The subtitle and the overlays are saved from their own images, so the PNG keeps their transparency.
        bool saved = overlay          ? rty::save_dib_png(overlay->picture().bitmap, path)
                     : target == hwnd ? rty::save_dib_png(g_image.bitmap, path)
                                      : rty::save_screenshot(target, path);
        return saved ? "ok" : "err can't save the screenshot";
    }
    if (name == "theme") {  // no argument: report; `theme <system|light|dark|a theme file's name>` picks one
        if (!arg.empty() && !g_window->set_theme(arg)) return "err no theme " + arg + " (see `themes`)";
        return "ok theme=" + g_window->theme_id() + " name=" + g_window->theme_preset().name +
               " dark=" + (g_window->dark() ? "true" : "false");
    }
    if (name == "themes") {  // every theme offered: `id=Name`, the picked one as `*id=Name*`
        std::string out = "ok";
        auto add = [&](const std::string& id, const std::string& label) {
            std::string item = id + "=" + label;
            out += (out == "ok" ? " " : " | ") + (id == g_window->theme_id() ? "*" + item + "*" : item);
        };
        add("system", "Follow Windows");
        for (auto& t : g_window->themes()) add(t.id, t.name);
        return out;
    }
    if (name == "picker") return g_window->picker_command(arg);
    if (name == "scroll") return g_window->scroll(arg);
    if (name == "dropdown") return g_window->dropdown(arg);
    if (name == "home-setup")
        return g_window->home_setup();  // as shown, not recomputed  // the settings page shown, to a row or an end
    if ((name == "plugins" || name == "plugin-test" || name == "outputs" || name == "output" || name == "result" ||
         name == "model" || name == "transcribe" || name == "capture" || name == "detect" || name == "live" ||
         name == "devices" || name == "shortcut" || name == "plugin-info" || name == "setup" || name == "setups" ||
         name == "models") &&
        !g_plugins)
        return "err still starting";
    if (name == "result") return result_command(arg);
    if (name == "detect") return detect_command(arg);
    if (name == "shortcut") return run_shortcut(arg);  // as if its keys were pressed
    if (name == "devices") {                           // the Input page's sources and models
        std::string out = "ok";
        for (auto& s : g_sources) out += " | " + s.first;
        for (auto& m : g_models) out += " | model: " + m.first;
        for (auto& c : g_catalog) out += " | download: " + c.label;
        return out;
    }
    if (name == "models") {  // every engine's catalog and the graphics card, as one JSON line (docs/pages/ipc.md)
        nlohmann::json j = {{"gpu", nullptr}, {"models", nlohmann::json::array()}};
        if (auto g = rty::gpu_info())
            j["gpu"] = {{"name", g->name}, {"total_bytes", g->total_bytes}, {"free_bytes", g->free_bytes}};
        for (auto& c : rty::plugins::model_catalog(*g_plugins, g_model_dirs))
            j["models"].push_back({{"engine", c.engine},
                                   {"name", c.info->name},
                                   {"download_bytes", c.info->download_bytes},
                                   {"vram_bytes", c.info->vram_bytes},
                                   {"license", c.info->license},
                                   {"on_disk", !c.path.empty()}});
        return "ok " + j.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
    }
    if (name == "fetch" && arg.rfind("start ", 0) == 0) {  // `fetch start <model>`: a catalog model, by its name
        for (auto& c : g_catalog)
            if (c.name == arg.substr(6)) {
                std::error_code ec;
                if (std::filesystem::exists(c.path, ec)) return "err " + c.name + " is already downloaded";
                if (!start_fetch(hwnd, c)) return "err " + g_fetching + " is already downloading";
                return "ok downloading " + c.name;
            }
        return "err no model to download named " + arg.substr(6);
    }
    if (name == "fetch" && arg == "cancel") return cancel_fetch(hwnd) ? "ok cancelled" : "err nothing is downloading";
    if (name == "fetch" && (arg.empty() || arg == "state")) {  // idle, downloading <model>: ..., done ..., err <why>
        std::lock_guard<std::mutex> lock(g_fetch_mutex);
        return fetch_reply(g_fetch_state);
    }
    if (name == "fetch") return "err usage: fetch [state] | fetch start <model> | fetch cancel";
    if (name == "live") {  // `live start <engine>`, `live stop`, `live state`, `live heard`...: docs/pages/ipc.md
        std::string why;
        if (arg.rfind("start ", 0) == 0) {
            auto* engine = instance(g_engines, arg.substr(6));
            if (!engine) return "err no engine plugin named " + arg.substr(6);
            rty::audio::CfarConfig config;
            {
                std::lock_guard<std::mutex> lock(g_listen_mutex);
                config = g_listen;
            }
            if (!g_pipeline->start(engine, nullptr, config, why)) return "err " + why;
            return "ok " + g_pipeline->state();
        }
        if (arg == "heard") return "ok " + g_pipeline->take_heard();
        if (arg == "lose") return g_pipeline->lose_device_for_test(), "ok " + g_pipeline->state();  // as if unplugged
        if (arg.rfind("feed ", 0) == 0) {  // a file's speech, silently, as if the device had played it all at once
            std::vector<float> samples;
            if (!g_pipeline->running()) return "err not listening";
            if (!rty::audio::read_file(widen(arg.substr(5)), samples, why)) return "err " + why;
            g_pipeline->hear_for_test(samples.data(), samples.size());
            return "ok " + g_pipeline->state();
        }
        if (arg == "stop")
            stop_listening();
        else if (arg != "state")
            return "err usage: live start <engine>|stop|state|heard|lose|feed <audio file>";
        return "ok " + g_pipeline->state();
    }
    if (name == "play") {  // `play <audio file>` on the default output, `play stop`
        std::string why;
        if (arg == "stop")
            rty::audio::stop_playing();
        else if (!rty::audio::play_file(widen(arg), why))
            return "err " + why;
        return std::string("ok playing=") + (rty::audio::playing() ? "1" : "0");
    }
    if (name == "output") return g_window->output_command(arg);
    if (name == "setups") {  // every ready-made setup: id, name, description; `*` the one in use
        std::string out = "ok", current = rty::app::current_setup();
        for (auto& s : rty::app::setups())
            out += (out == "ok" ? " " : " | ") + std::string(s.id == current ? "*" : "") + s.id + " " + s.name + ": " +
                   s.description;
        return out;
    }
    if (name ==
        "setup") {  // no argument: the one in use; `setup <id>` applies one (`tray menu setup:<id>` as the tray)
        if (arg.empty()) return "ok " + rty::app::current_setup();
        std::string why;
        if (!rty::app::apply_setup(arg, why)) return "err " + why;
        return "ok " + rty::app::current_setup();
    }
    if (name == "outputs") {  // every output: name, version, status
        std::string out = "ok";
        for (auto& row : g_router->rows())
            out += (out == "ok" ? " " : " | ") + row.name + " " + row.version + " " + row.status;
        return out;
    }
    if (name == "plugins") {  // every plugin found: loaded ones with kind and version, rejected ones with the reason
        std::string out = "ok";
        for (auto& line : plugin_lines(*g_plugins)) out += (out == "ok" ? " " : " | ") + line;
        return out;
    }
    if (name == "plugin-info") {  // a loaded plugin's plain name, description and icon
        for (auto& p : g_plugins->plugins())
            if (p.info && p.name == arg)
                return std::string("ok display_name=") + p.info->display_name +
                       " | description=" + p.info->description + " | icon=" + p.info->icon;
        return "err no loaded plugin named " + arg;
    }
    if (name == "plugin-setting") return g_window->plugin_setting(arg);
    if (name == "plugin-field") return g_window->plugin_field(arg);
    if (name == "advanced") return g_window->advanced(arg);
    if (name == "page") return g_window->page_rows(arg);
    if (name == "dialog-check") return rty::app::dialog_check();  // the folder/file dialogs' thread, never shown
    if (name == "find") return g_window->find(arg);
    if (name == "keys") return g_window->capture_keys(arg);
    if (name == "plugin-test") {  // drives a plugin's instance once: proves the whole ABI round trip
        if (auto* engine = instance(g_engines, arg)) {
            std::vector<rty::models::Result> results;
            std::vector<float> second(16000, 0.0f);
            if (!engine->load(L"")) return "err load failed";
            engine->process(second.data(), second.size(), results);
            if (results.empty()) return "err no results";
            return "ok results=" + std::to_string(results.size()) + " flags=" + std::to_string(results[0].flags) +
                   " language=" + results[0].language + " text=" + results[0].text;
        }
        return "err no loaded engine plugin named " + arg + " (outputs: use output and result)";
    }
    // `capture start` (default output, loopback), `capture start <Listen to label>`, `capture stop`, `capture take
    // <engine>`
    if (name == "capture") {
        static rty::audio::Capture capture;
        std::string why;
        if (arg == "start") {
            if (!capture.start_loopback(why)) return "err " + why;
            LOG_INFO(g_log, "recording %s (loopback)", capture.device_name().c_str());
            return "ok recording " + capture.device_name();
        }
        if (arg.rfind("start ", 0) == 0) {
            auto s =
                std::find_if(g_sources.begin(), g_sources.end(), [&](auto& o) { return o.first == arg.substr(6); });
            if (s == g_sources.end()) return "err no source " + arg.substr(6) + " (see devices)";
            if (!capture.start(&s->second, why)) return "err " + why;
            LOG_INFO(g_log, "recording %s", s->first.c_str());
            return "ok recording " + capture.device_name();
        }
        if (arg == "stop") {
            capture.stop();
            return "ok stopped";
        }
        if (arg.rfind("save ", 0) == 0) {  // `capture save <wav path>`: what was recorded so far, as a file
            std::vector<float> samples = capture.take();
            if (!rty::audio::write_wav(widen(arg.substr(5)), samples, why)) return "err " + why;
            return "ok seconds=" + std::to_string(samples.size() / rty::audio::SAMPLE_RATE);
        }
        if (arg.rfind("take ", 0) == 0) {
            auto* engine = instance(g_engines, arg.substr(5));
            if (!engine) return "err no engine plugin named " + arg.substr(5);
            std::vector<float> samples = capture.take();
            float peak = 0;
            for (float v : samples) peak = std::fmax(peak, std::fabs(v));
            char head[96];
            std::snprintf(head, sizeof head,
                          "ok seconds=%.1f peak=%.3f text=", samples.size() / (double)rty::audio::SAMPLE_RATE, peak);
            std::vector<rty::models::Result> results;
            if (!samples.empty()) engine->process(samples.data(), samples.size(), results);
            std::string out = head;
            for (auto& r : results) out += r.text + " ";
            LOG_INFO(g_log, "capture take: %.1f s, %zu results", samples.size() / (double)rty::audio::SAMPLE_RATE,
                     results.size());
            LOG_TRACE(g_log, "%s", out.c_str());  // the text only at trace (privacy)
            return out;
        }
        return "err usage: capture start [<source>]|stop|take <engine>|save <wav path>";
    }
    if (name == "model" || name == "transcribe") {  // `model <engine> <model path>`, `transcribe <engine> <audio file>`
        size_t sp2 = arg.find(' ');
        auto* engine = instance(g_engines, arg.substr(0, sp2));
        if (!engine || sp2 == std::string::npos) return "err usage: " + name + " <engine plugin> <path>";
        std::wstring path = widen(arg.substr(sp2 + 1));
        if (name == "model") {
            if (!engine->load(path)) return "err not loaded, see the log";
            g_loaded_model = load_key(arg.substr(0, sp2), rty::narrow(path));
            return "ok loaded";
        }
        std::vector<float> samples;
        std::string why;
        if (!rty::audio::read_file(path, samples, why)) return "err " + why;
        std::vector<rty::models::Result> results;
        engine->process(samples.data(), samples.size(), results);
        if (results.empty()) return "err no text, see the log";
        std::string out = "ok language=" + results[0].language + " text=";
        for (auto& r : results) out += r.text + " ";
        out.pop_back();
        return out;
    }
    if (name == "debug-log-has") {
        if (!g_debug_window) return "err no debug window: start R-TP0 with --debug";
        return g_debug_window->log_contains(arg) ? "ok" : "err not in the Log page: " + arg;
    }
    if (name ==
        "settings-control") {  // `settings-control <key>` reads a Subtitles page control, `... <key> <value>` types
        size_t sp2 = arg.find(' ');
        std::string key = arg.substr(0, sp2), text;
        if (sp2 != std::string::npos && !g_window->set_control_text(key, arg.substr(sp2 + 1)))
            return "err can't set control " + key + " to " + arg.substr(sp2 + 1);
        if (!g_window->control_text(key, text)) return "err unknown control: " + key;
        return "ok " + key + "=" + text;
    }
    return "err unknown command: " + name;
}

/// Registers the subtitle's and the overlay's commands (#281, step 3): the text, its style, the message pill, the
/// subtitle window's state and buttons, the subtitle styles and Home's warning. Their state is main's (g_text, g_pill,
/// relayout()), so they register from here.
/// @param hwnd The subtitle window.
static void register_overlay_commands(HWND hwnd) {
    using rty::app::commands::Stage;
    using rty::app::commands::USAGE;
    using Arg = const std::string&;
    auto add = [](rty::app::commands::Command c) {
        if (!g_commands.add(std::move(c))) LOG_ERROR(g_log, "a command is registered twice");
    };
    add({"text", "text <text>", Stage::Window, [hwnd](std::string arg) {  // "\n" in the argument starts a paragraph
             for (size_t i; (i = arg.find("\\n")) != std::string::npos;) arg.replace(i, 2, "\n");
             g_text = widen(arg);
             g_settled = g_text.size();
             relayout(hwnd);
             return std::string("ok");
         }});
    add({"get", "get <key>", Stage::Window, [hwnd](Arg arg) { return style_command(hwnd, false, arg); }});
    add({"set", "set <key> <value>", Stage::Window, [hwnd](Arg arg) { return style_command(hwnd, true, arg); }});
    // The message pill: what it says; `pill <kind> [<0..1>] <text>` shows one; `pill end` ends the progress, `pill
    // clear` everything.
    add({"pill", "pill [state | end | clear | info|warning <text> | progress <0..1> <text>]", Stage::Window,
         [hwnd](Arg arg) {
             static const char* const KINDS[] = {"info", "progress", "warning"};
             if (arg.empty() || arg == "state") {
                 auto m = g_pill.current((int64_t)GetTickCount64());
                 if (!m) return std::string("ok none");
                 std::string out = std::string("ok kind=") + KINDS[(int)m->kind] + " text=" + m->text;
                 if (m->progress >= 0) out += " progress=" + std::to_string((int)std::lround(m->progress * 100)) + "%";
                 out += " shown=" + std::string(g_pill_overlay.visible() ? "1" : "0");
                 return out + " height=" + std::to_string(g_pill_overlay.picture().height);  // follows the subtitle
             }
             if (arg == "end" || arg == "clear") {
                 arg == "end" ? g_pill.end_progress() : g_pill.clear();
                 refresh_pill(hwnd);
                 return std::string("ok");
             }
             std::istringstream in(arg);
             std::string kind;
             in >> kind;
             for (int k = 0; k < 3; ++k) {
                 if (kind != KINDS[k]) continue;
                 float progress = -1;
                 if (k == (int)PillKind::Progress && !(in >> progress))
                     return std::string("err usage: pill progress <0..1> <text>");
                 std::string text;
                 std::getline(in >> std::ws, text);
                 if (text.empty()) return std::string("err no text");
                 pill(hwnd, (PillKind)k, text, 0, progress);
                 return std::string("ok");
             }
             return USAGE;
         }});
    add({"subtitle",
         "subtitle [place <x> <y> <width> | hit <x> <y> | under <x> <y> | hover [<button>] | leave | "  // not shown
         "click|press|release|tip <button> | drag <x> <y> [free] | drop | move | done | cancel | reset | idle | "
         "key enter|esc]",
         Stage::Window, [hwnd](Arg arg) { return subtitle_command(hwnd, arg); }});
    // No argument: report (`custom` after a change by hand); `<id>` picks one.
    add({"subtitle-style", "subtitle-style [<id>]", Stage::Window, [](Arg arg) {
             if (!arg.empty() && !g_window->set_subtitle_style(arg))
                 return "err no subtitle style " + arg + " (see `subtitle-styles`)";
             return "ok subtitle-style=" + g_window->subtitle_style();
         }});
    add({"subtitle-styles", "subtitle-styles", Stage::Window, [](Arg) {  // `id=Label`, the one in use as `*id=Label*`
             std::string out = "ok", now = g_window->subtitle_style();
             for (auto& [id, label] : g_window->subtitle_styles()) {
                 std::string item = id + "=" + label;
                 out += (out == "ok" ? " " : " | ") + (id == now ? "*" + item + "*" : item);
             }
             return out;
         }});
    add({"state", "state", Stage::Window, [hwnd](Arg) {
             RECT r;
             GetWindowRect(hwnd, &r);
             bool topmost = GetWindowLongW(hwnd, GWL_EXSTYLE) & WS_EX_TOPMOST;
             char buf[160];
             std::snprintf(buf, sizeof buf, "ok visible=%d topmost=%d rect=%ld,%ld,%ld,%ld settings=%s text=",
                           (int)IsWindowVisible(hwnd), (int)topmost, r.left, r.top, r.right - r.left, r.bottom - r.top,
                           g_window->visible() ? "visible" : "hidden");
             return buf + narrow(g_text);  // text last: it may contain spaces
         }});
    // The current warning; `set <id>|<title>|<text>|<action>[|<details>]`, `clear <id>`, `click|close|details`.
    add({"warning", "warning [set <id>|<title>|<text>|<action>[|<details>] | clear <id> | click | close | details]",
         Stage::Window, [](Arg arg) {
             std::string verb = arg.substr(0, arg.find(' ')),
                         rest = arg.find(' ') == std::string::npos ? "" : arg.substr(arg.find(' ') + 1);
             if (verb == "set") {
                 std::vector<std::string> p;
                 for (size_t at = 0;;) {
                     size_t bar = rest.find('|', at);
                     p.push_back(rest.substr(at, bar - at));
                     if (bar == std::string::npos) break;
                     at = bar + 1;
                 }
                 if ((p.size() != 4 && p.size() != 5) || p[0].empty())
                     return std::string("err usage: warning set <id>|<title>|<text>|<action>[|<details>]");
                 rty::app::set_warning(
                     {p[0], widen(p[1]), widen(p[2]), widen(p[3]), p.size() == 5 ? widen(p[4]) : L""});
             } else if (verb == "clear") {
                 rty::app::clear_warning(rest);
             } else if (verb == "click" || verb == "close" || verb == "details") {
                 if (!g_window->click_warning(verb == "click" ? "button" : verb))
                     return std::string("err no such button on Home's warning bar");
             } else if (!verb.empty()) {
                 return USAGE;
             }
             const rty::app::Warning* w = rty::app::current_warning();
             return w ? "ok " + w->id + " | " + narrow(w->title) + " | " + narrow(w->text) + " | " + narrow(w->action)
                      : std::string("ok none");
         }});
}

/// Registers the commands main keeps itself (#281): those of the tray, the first run, About, Report a problem and the
/// Plugins page, and the app's own. Each module registers the rest next to its code (docs/pages/ipc.md).
/// @param hwnd The subtitle window.
static void register_commands(HWND hwnd) {
    using rty::app::commands::Stage;
    using Arg = const std::string&;
    auto add = [](rty::app::commands::Command c) {
        if (!g_commands.add(std::move(c))) LOG_ERROR(g_log, "a command is registered twice");
    };
    add({"ping", "ping", Stage::Window, [](Arg) { return std::string("ok pong"); }});
    add({"version", "version", Stage::Window, [](Arg) { return std::string("ok " RTY_VERSION); }});
    add({"tray", "tray [open | menu [<id> | open | close] | update <version>|none | icon <path.png>]", Stage::Tray,
         [hwnd](Arg arg) { return tray_command(hwnd, arg); }});
    add({"firstrun", "firstrun [state | show | next | back | skip | pick <n> | choose <key> <value> | cancel]",
         Stage::Tray, [](Arg arg) { return g_first_run->command(arg); }});
    add({"about", "about [link <name>|autostart [on|off]|details|copy|run-setup]", Stage::Tray, about_command});
    add({"report", "report [show|close|type \"<text>\"|expand on|off|copy|url [\"<text>\"]]", Stage::Tray,  // not shown
         report_command});
    add({"plugins-page", "plugins-page [info|advanced on|off|toggle <output> on|off|link <name>]",  // not shown
         Stage::Tray, plugins_page_command});
    add({"log-level", "log-level [<level>]", Stage::Window, [](Arg arg) {
             rty::logging::Level level;
             if (!arg.empty()) {
                 if (!rty::logging::level_from_name(arg, level)) return "err unknown log level: " + arg;
                 rty::logging::set_level(level);
             }
             return std::string("ok log-level=") + rty::logging::level_name(rty::logging::level());
         }});
    add({"verbosity", "verbosity [0-" + std::to_string(rty::logging::MAX_VERBOSITY) + "]", Stage::Window, [](Arg arg) {
             if (!arg.empty()) {
                 if (arg.size() != 1 || arg[0] < '0' || arg[0] > '0' + rty::logging::MAX_VERBOSITY)
                     return "err verbosity must be 0-" + std::to_string(rty::logging::MAX_VERBOSITY);
                 rty::logging::set_verbosity(arg[0] - '0');
             }
             return "ok verbosity=" + std::to_string(rty::logging::verbosity());
         }});
    add({"crash", "crash [cpp]", Stage::Window, [](Arg arg) {
             if (arg == "cpp") throw std::runtime_error("deliberate crash for testing");
             *(volatile int*)16 = 1;
             return std::string("ok");
         }});
    add({"quit", "quit", Stage::Window, [hwnd](Arg) {
             // shortcut: quit after 200 ms so the reply gets sent first; fine for a local socket.
             SetTimer(hwnd, QUIT_TIMER, 200, nullptr);
             return std::string("ok");
         }});
    g_commands.fallback([hwnd](Arg line) { return handle_command(hwnd, line); });  // what isn't moved yet
    register_overlay_commands(hwnd);
}

/// The subtitle window's procedure: drawing, timers, hotkeys, edit mode, and the app's own messages.
/// @wndproc
static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (g_tray && g_tray->handle(msg, wp, lp)) return 0;
    switch (msg) {
    case WM_TRAY_MENU:
        if (g_tray) g_tray->open_menu();
        return 0;
    case WM_IPC_COMMAND: {
        auto* cmd = (IpcCommand*)lp;
        cmd->reply = g_commands.dispatch(cmd->line);
        return 0;
    }
    case WM_INPUT_APPLY:
        if (g_pipeline) apply_input(hwnd);
        return 0;
    case WM_MODEL_LOADED: {
        std::unique_ptr<std::string> loaded((std::string*)lp);
        g_load.join();
        g_pill.end_progress();
        size_t path = loaded->find('|') + 1;
        std::string file = loaded->substr(path, loaded->rfind('|') - path);
        if (wp) {
            g_loaded_model = *loaded;
            pill(hwnd, PillKind::Info, "Speech model ready", rty::app::Pill::SHORT_MS);
            rty::app::clear_warning("model");
        } else {
            rty::app::set_warning({"model", L"The speech model didn't start",
                                   L"Pick a smaller one, or turn off \"Use the graphics card\".", L"Open Speech model",
                                   widen("The engine couldn't load " + file + "."),
                                   [] { g_window->select_page(rty::app::page_id::SPEECH_MODEL); }});
            g_input.listen = false;
            g_window->plugin_setting("input listen false");
            LOG_WARN(g_log, "the engine couldn't load %s (its own log lines say why)", file.c_str());
            pill(hwnd, PillKind::Warning,
                 "The speech model didn't start. Pick a smaller one, or turn off \"Use the graphics card\".");
        }
        g_input_applied = InputChoice{};  // apply again: listening starts with the loaded model
        if (g_pipeline) apply_input(hwnd);
        return 0;
    }
    case WM_RESULT_DELIVER: {
        std::unique_ptr<rty::models::Result> r((rty::models::Result*)lp);
        if (g_router) g_router->deliver(*r);
        return 0;
    }
    case WM_PLUGIN_FIELD: {
        std::unique_ptr<std::string> change((std::string*)lp);
        std::string reply = g_window->plugin_setting(*change);
        if (reply.rfind("ok", 0) != 0) LOG_WARN(g_log, "plugin field %s: %s", change->c_str(), reply.c_str());
        return 0;
    }
    case WM_FETCH_DONE: {
        std::unique_ptr<std::string> why((std::string*)lp);
        g_fetch.join();
        {
            std::lock_guard<std::mutex> lock(g_fetch_mutex);
            g_fetch_state = {why->empty() ? rty::app::Download::Phase::Done : rty::app::Download::Phase::Failed,
                             g_fetching};
            // IPC `fetch`, the first run and the log name the model; the pill doesn't.
            if (!why->empty()) g_fetch_state.error = "Couldn't download the model " + g_fetching + ": " + *why;
        }
        g_pill.end_progress();
        g_pill.end_download_news();
        if (why->empty()) {
            refresh_pill(hwnd);  // failed: the warning below does it, without a blink before
            rty::app::clear_warning("download");
            LOG_INFO(g_log, "downloaded the model %s, verified (SHA-256)", g_fetching.c_str());
            discard_downloads();  // the user settled on this model
        }
        if (!why->empty()) {
            LOG_WARN(g_log, "Couldn't download the model %s: %s", g_fetching.c_str(), why->c_str());
            g_input.listen = false;
            g_window->plugin_setting("input listen false");
            pill(hwnd, PillKind::Warning, "Couldn't download the speech model: " + *why + ". Press Start to try again.",
                 0, -1, true);
            std::wstring line = widen(*why);
            if (!line.empty()) line[0] = towupper(line[0]);
            rty::app::set_warning({"download", L"Couldn't download the speech model", line + L".", L"Try again"});
        }
        g_fetching.clear();
        if (g_window) g_window->refresh_models();  // downloaded, or back to its size
        g_input_applied = InputChoice{};           // apply again: listening starts with the new model
        if (g_pipeline) apply_input(hwnd);
        return 0;
    }
    case WM_PIPELINE_RESULT: {
        std::unique_ptr<rty::models::Result> r((rty::models::Result*)lp);
        if (g_router && g_pipeline && g_pipeline->is_current(wp)) g_router->send(*r);  // not after a stop
        return 0;
    }
    case WM_PILL: {
        std::unique_ptr<rty::app::PillMessage> m((rty::app::PillMessage*)lp);
        if (m) pill(hwnd, m->kind, m->text, (int)wp, m->progress, m->download);
        return 0;
    }
    case WM_HOTKEY:
        if (wp == MOVE_ESC_HOTKEY || wp == MOVE_ENTER_HOTKEY) stop_moving(hwnd, wp == MOVE_ENTER_HOTKEY);
        if (wp >= 1 && wp <= std::size(SHORTCUTS) && g_plugins) run_shortcut(SHORTCUTS[wp - 1].key);
        return 0;
    case WM_SHORTCUT_TAKEN: {
        std::unique_ptr<std::string> combo((std::string*)lp);
        pill(hwnd, PillKind::Warning,  // the same words as Home's bar: the keys, then the action they were for
             *combo + " is taken by another app. Pick other keys for " + SHORTCUTS[wp].label + ".");
        rty::app::set_warning({std::string("shortcut:") + SHORTCUTS[wp].key,
                               widen(*combo) + L" is taken by another app",
                               L"Pick other keys for " + widen(SHORTCUTS[wp].label) + L".",  // which one (greta)
                               L"Change shortcut"});
        return 0;
    }
    case WM_DEVICES:
        if (g_plugins && g_device_watch) refresh_devices();
        return 0;
    case WM_TIMER:
        if (wp == QUIT_TIMER) DestroyWindow(hwnd);
        if (wp == PILL_TIMER) refresh_pill(hwnd);
        if (wp == LINGER_TIMER && g_on_screen) g_on_screen->tick();
        // shortcut: the tooltip follows listening on this 250 ms timer; a hook where listening changes would be exact.
        if (wp == LINGER_TIMER) refresh_tray();
        if (wp == LINGER_TIMER && g_first_run) g_first_run->listening_changed();
        if (wp == POINTER_TIMER) follow_pointer(hwnd);
        if (wp == ROW_HOVER_TIMER) {
            KillTimer(hwnd, ROW_HOVER_TIMER);
            g_row_up = !editing();
            fade(hwnd);
        }
        if (wp == ROW_FADE_TIMER) fade(hwnd);
        if (wp == MOVE_IDLE_TIMER) {
            LOG_INFO(g_log, "move mode untouched for %u s", MOVE_IDLE_MS / 1000);
            stop_moving(hwnd, false);
        }
        return 0;
    case WM_MOUSEACTIVATE:  // a click never activates it: a fullscreen game in front keeps the focus
        return MA_NOACTIVATE;
    case WM_NCHITTEST: {  // edit mode: the box moves, its left and right edges change the width; locked otherwise
        if (!editing()) return HTCLIENT;
        RECT r;
        GetWindowRect(hwnd, &r);
        int x = (short)LOWORD(lp), edge = rty::app::px(8);
        return x < r.left + edge ? HTLEFT : x >= r.right - edge ? HTRIGHT : HTCAPTION;
    }
    case WM_GETMINMAXINFO:
        ((MINMAXINFO*)lp)->ptMinTrackSize.x = rty::app::px(MIN_WIDTH);
        return 0;
    case WM_WINDOWPOSCHANGED:  // a new width: redraw at it (the height follows the text); the bar follows a move
        if (!(((WINDOWPOS*)lp)->flags & SWP_NOSIZE) && ((WINDOWPOS*)lp)->cx != g_image.width)
            relayout(hwnd);
        else if (!(((WINDOWPOS*)lp)->flags & SWP_NOMOVE))
            place_move_bar(hwnd);
        if (g_pill_overlay.visible()) refresh_pill(hwnd);  // it follows the subtitle
        if (g_row.visible()) draw_row(hwnd);               // the buttons too
        break;
    case WM_ENTERSIZEMOVE: {  // where the mouse holds it, for move_step()
        // Windows' drag loop still sends timers: a drag held still must not time out under the mouse.
        KillTimer(hwnd, MOVE_IDLE_TIMER);
        POINT c;
        RECT w;
        GetCursorPos(&c);
        GetWindowRect(hwnd, &w);
        g_grab = {c.x - w.left, c.y - w.top};
        break;
    }
    case WM_MOVING: {  // Alt held: no snapping
        DWORD at = GetMessagePos();
        move_step(hwnd, *(RECT*)lp, {GET_X_LPARAM(at), GET_Y_LPARAM(at)}, GetKeyState(VK_MENU) < 0);
        return TRUE;
    }
    case WM_EXITSIZEMOVE:
        touched_moving(hwnd);  // the idle time-out starts again after the drag
        hide_anchors();
        save_place(hwnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

/// `r-tp0.exe --send <command...>`: send one command to the running instance, print the reply.
/// @param argc The argument count.
/// @param argv The arguments.
/// @param first Where the command starts: after `--send`.
/// @return The exit code: 0 reply "ok...", 1 reply "err...", 2 no running instance.
static int send_mode(int argc, wchar_t** argv, int first) {
    std::wstring line;
    for (int i = first; i < argc; ++i) line += (i > first ? L" " : L"") + std::wstring(argv[i]);
    std::string reply;
    if (!ipc_send(narrow(line), reply)) reply = "err no running instance";
    reply += "\n";
    DWORD n;
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), reply.data(), (DWORD)reply.size(), &n, nullptr);
    return reply.rfind("ok", 0) == 0 ? 0 : reply.find("no running instance") != std::string::npos ? 2 : 1;
}

/// The entry point: `--send` mode, or the app (single instance per IPC port; `--settings-dir <dir>` for tests).
/// @param inst The app's instance.
/// @param prev Unused.
/// @param cmd Unused; the arguments are read with CommandLineToArgvW.
/// @param show Unused.
/// @return The exit code.
int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    int argc;
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    // `--ipc-port <n>`: another IPC port, so several copies can run at once (tests); `--ipc-port <n> --send ...` too.
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::wstring(argv[i]) != L"--ipc-port") continue;
        int port = _wtoi(argv[i + 1]);
        if (port < 1 || port > 65535) {
            DWORD n;
            const char err[] = "err --ipc-port needs a port from 1 to 65535\n";
            WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), err, sizeof err - 1, &n, nullptr);
            return 1;
        }
        ipc_set_port((unsigned short)port);
    }
    int send = argc >= 3 && std::wstring(argv[1]) == L"--ipc-port" ? 3 : 1;
    if (argc >= send + 2 && std::wstring(argv[send]) == L"--send") return send_mode(argc, argv, send + 1);
    if (argc >= 2 && std::wstring(argv[1]) == L"--version") {
        DWORD n;
        const char version[] = "R-TP0 " RTY_VERSION "\n";
        WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), version, sizeof version - 1, &n, nullptr);
        return 0;
    }

    // Settings: %APPDATA%\R-TP0\settings.ini, plugins' in plugins\<name>\ there. `--settings-dir <dir>`
    // replaces the folder (tests use a fresh one).
    std::wstring settings_dir;
    for (int i = 1; i + 1 < argc; ++i)
        if (std::wstring(argv[i]) == L"--settings-dir") settings_dir = argv[i + 1];
    if (settings_dir.empty()) {
        const wchar_t* appdata = _wgetenv(L"APPDATA");
        settings_dir = std::wstring(appdata ? appdata : L".") + L"\\R-TP0";
    }
    std::error_code ec;
    bool first_start = !std::filesystem::exists(settings_dir + L"\\settings.ini", ec);
    rty::settings::Store settings(settings_dir + L"\\settings.ini", g_log);
    // `--dpi <n>`, for developers: lay out as at that DPI (144: 150 %) on any screen, for screenshots.
    for (int i = 1; i + 1 < argc; ++i)
        if (std::wstring(argv[i]) == L"--dpi") rty::app::set_dpi(_wtoi(argv[i + 1]));
    for (int i = 1; i + 1 < argc; ++i)
        if (std::wstring(argv[i]) == L"--compat" && std::wstring(argv[i + 1]) == L"win10")
            rty::app::set_compat_win10(true);
    // `--slow-devices <ms>`, for tests: Windows' audio service takes that long to list the devices.
    for (int i = 1; i + 1 < argc; ++i)
        if (std::wstring(argv[i]) == L"--slow-devices") rty::audio::slow_devices_for_test(_wtoi(argv[i + 1]));
    // `--lang <language>`: that language for this run; also reads languages\<language>.ini in the settings folder.
    std::string lang_why;
    for (int i = 1; i + 1 < argc; ++i)
        if (std::wstring(argv[i]) == L"--lang")
            rty::lang::set_language(narrow(argv[i + 1]), settings_dir + L"\\languages\\" + argv[i + 1] + L".ini",
                                    lang_why);
    rty::place::migrate(settings, rty::app::px(1000) / 1000.0, g_log);
    // Text appears while someone talks: longer clips, so that sentences stay whole (issue #16).
    move_defaults(settings, "clips_moved", {{"post_ms", "500", "1000"}, {"max_ms", "5000", "25000"}});
    // First start: a new user must learn how to reach the settings (issue #68); on the pill once the window is up.
    std::string start_hint = first_start
                                 ? "R-TP0 is running. Press " +
                                       settings.get("shortcuts", "debug", default_keys("debug")) + " to open Settings."
                                 : "";
    load_style(settings);
    g_style.scale = (float)rty::app::px(1000) / 1000;
    g_settings = &settings;

    ULONG_PTR gdiplus;
    Gdiplus::GdiplusStartupInput gdiplus_input;
    if (Gdiplus::GdiplusStartup(&gdiplus, &gdiplus_input, nullptr) != Gdiplus::Ok) return 1;

    WNDCLASSW wc{};
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"rty-subtitle";
    RegisterClassW(&wc);

    // Subtitle box: where the user left it; it grows downward.
    rty::place::Rect place =
        rty::place::load(settings, screens(), rty::app::px(MIN_WIDTH), rty::app::px(DEFAULT_HEIGHT), g_log);
    // Never activated, and click-through until the mouse is where it acts (follow_pointer).
    HWND hwnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT,
                                wc.lpszClassName, L"R-TP0", WS_POPUP, place.left, place.top, place.width(),
                                place.height(), nullptr, nullptr, inst, nullptr);
    if (!hwnd) return 1;
    // The buttons on its corner: owned, so above it; never activated; click-through until shown under the cursor.
    rty::app::Overlay::Options row;
    row.name = L"rty-buttons";
    row.title = L"Subtitle buttons";
    row.owner = hwnd;
    auto button_under = [hwnd](int x, int y) {
        POINT at = g_row.pos();
        return button_at(hwnd, {at.x + x, at.y + y});
    };
    row.press = [button_under](int x, int y) { return press_button(button_under(x, y)); };
    row.release = [hwnd, button_under](int x, int y) { release_button(hwnd, button_under(x, y)); };
    g_row.open(row);
    rty::app::Overlay::Options bar;  // never activated: the subtitle keeps the keys (Enter, Esc)
    bar.name = L"rty-move-bar";
    bar.title = L"Move subtitles";
    bar.owner = hwnd;
    bar.through = false;
    bar.hand = true;
    bar.release = [hwnd](int x, int y) {
        if (PtInRect(&g_bar_done, {x, y})) stop_moving(hwnd, true);
        if (PtInRect(&g_bar_reset, {x, y})) reset_place(hwnd);
    };
    g_move_bar.open(bar);
    g_row_tip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr, WS_POPUP | TTS_NOPREFIX | TTS_ALWAYSTIP, 0, 0,
                                0, 0, g_row.hwnd(), nullptr, inst, nullptr);
    for (int i = 0; i < BUTTON_COUNT; ++i) {
        TTTOOLINFOW tool{sizeof tool, TTF_SUBCLASS, g_row.hwnd(), (UINT_PTR)i + 1};
        tool.lpszText = (LPWSTR)L"";
        SendMessageW(g_row_tip, TTM_ADDTOOLW, 0, (LPARAM)&tool);
    }
    relayout(hwnd);
    ShowWindow(hwnd, SW_SHOWNOACTIVATE);
    SetTimer(hwnd, POINTER_TIMER, POINTER_MS, nullptr);

    // Before the IPC server starts: commands use it.
    rty::app::SettingsWindow debug(
        inst, g_style,
        [hwnd, &settings] {
            relayout(hwnd);
            save_style(settings);
        },
        g_log);
    g_window = &debug;
    debug.on_setup = [](const std::string& id) { tray_setup(id); };
    debug.model_source.status = [](const std::string& name) -> std::wstring {
        for (auto& f : g_model_facts) {
            if (f.name != name) continue;
            std::error_code ec;
            std::wstring status = std::filesystem::exists(f.path, ec) ? L"\u2713 Downloaded"
                                  : f.name == g_fetching ? L"Downloading\u2026"
                                                         : rty::app::size_text(f.download_bytes) + L" download";
            if (f.vram_bytes) status += L" \u00b7 needs " + rty::app::size_text(f.vram_bytes) + L" of graphics memory";
            return status;
        }
        return L"";
    };
    debug.model_source.choice = [](const std::string& name) -> std::string {
        for (auto& f : g_model_facts)
            if (f.name == name) return f.value;
        return "";
    };
    debug.subtitles_page().on_move = [hwnd] { start_moving(hwnd); };
    debug.subtitles_page().on_reset = [hwnd] { reset_place(hwnd); };
    // The debug window, only for developers (`--debug`): made now, so it shows the log from here on.
    std::unique_ptr<rty::app::DebugWindow> debug_window;
    for (int i = 1; i < argc; ++i)
        if (std::wstring(argv[i]) == L"--debug")
            debug_window = std::make_unique<rty::app::DebugWindow>(inst, debug.fonts(), g_log);
    g_debug_window = debug_window.get();
    if (debug_window) {
        debug_window->set_palette(debug.colors());
        debug.on_theme = [&debug_window](const rty::app::Palette& p) { debug_window->set_palette(p); };
    }

    g_streams = new rty::app::ResultStreams(hwnd, WM_RESULT_DELIVER, g_log);
    auto serve_results = [](uintptr_t socket, const std::string& command) { g_streams->serve(socket, command); };
    register_commands(hwnd);
    g_commands.reached(rty::app::commands::Stage::Window);
    if (!ipc_serve(hwnd, g_log, serve_results)) {  // port taken: another instance is already running
        // Starting it again must not look like nothing happened: the running copy shows its settings window.
        AllowSetForegroundWindow(ASFW_ANY);  // we were just started, so we may hand the foreground on
        std::string reply;
        ipc_send("settings show", reply);
        return 3;
    }

    // Only now, as the single running instance: opening the run log wipes the previous run's.
    const wchar_t* local = _wgetenv(L"LOCALAPPDATA");
    std::wstring dir = std::wstring(local ? local : L".") + L"\\R-TP0";
    std::filesystem::create_directory(dir, ec);
    // A copy on its own port (--ipc-port) keeps its own log and dump: run-<port>.log, crash-<port>.dmp.
    std::wstring copy = ipc_port() == IPC_PORT ? L"" : L"-" + std::to_wstring(ipc_port());
    if (!rty::logging::open_file(dir + L"\\run" + copy + L".log")) {
        MessageBoxW(hwnd, (L"Can't write the log file in " + dir).c_str(), L"R-TP0", MB_ICONWARNING);
    }
    LOG_INFO(g_log, "started, IPC on 127.0.0.1:%d", ipc_port());
    if (!lang_why.empty()) LOG_WARN(g_log, "--lang: %s", lang_why.c_str());
    rty::app::install_crash_handler(dir + L"\\crash" + copy + L".dmp", g_log);

    // Multithreaded, for every thread that lists or opens audio devices; on this one, as it lasts as long as the app.
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    // The devices are listed while the plugins load, never on this thread.
    rty::audio::DeviceWatch device_watch([hwnd] { PostMessageW(hwnd, WM_DEVICES, 0, 0); });
    g_device_watch = &device_watch;

    // Plugins: shipped ones next to the .exe, then the user's in %LOCALAPPDATA%\R-TP0\plugins. `--plugin-dir <dir>`
    // replaces both.
    rty::plugins::Loader plugins(g_log, settings_dir + L"\\plugins");
    // shortcut: with LINGER_BY_SPEECH plugins get a fixed time; give them the share in the next plugin ABI (#132).
    plugins.subtitle = [] {
        bool by_speech = g_style.linger_ms == rty::render::LINGER_BY_SPEECH;
        return rty::plugins::Subtitle{g_style.sentences,
                                      by_speech ? rty::outputs::LINGER_UNKNOWN_MS : g_style.linger_ms};
    };
    plugins.set_field = [hwnd](const std::string& plugin, const std::string& key, const std::string& value) {
        PostMessageW(hwnd, WM_PLUGIN_FIELD, 0, (LPARAM) new std::string(plugin + " " + key + " " + value));
    };
    std::wstring plugin_dir;
    // Downloaded models: %LOCALAPPDATA%\R-TP0\models. Tests: `--models-dir <dir>`, and `--catalog-url <url>` to fetch
    // every catalog model from <url>/<its file name> (a local test server).
    if (local) g_models_dir = std::wstring(local) + L"\\R-TP0\\models";
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::wstring(argv[i]) == L"--plugin-dir") plugin_dir = argv[i + 1];
        if (std::wstring(argv[i]) == L"--models-dir") g_models_dir = argv[i + 1];
        if (std::wstring(argv[i]) == L"--catalog-url") g_catalog_url = narrow(argv[i + 1]);
    }
    if (!plugin_dir.empty()) {
        plugins.load_dir(plugin_dir);
    } else {
        wchar_t exe[MAX_PATH];
        GetModuleFileNameW(nullptr, exe, MAX_PATH);
        plugins.load_dir(std::filesystem::path(exe).replace_filename(L"plugins"));
        // The user's own extra plugins (per user, like everything else).
        if (const wchar_t* local = _wgetenv(L"LOCALAPPDATA"))
            plugins.load_dir(std::wstring(local) + L"\\R-TP0\\plugins");
    }
    for (auto& p : plugins.plugins()) {
        if (!p.info) continue;
        auto add = [&](auto& list) -> rty::plugins::PluginHost* {  // the plugin's object, into its kind's list
            using T = std::remove_pointer_t<decltype(list.back().object.get())>;
            list.push_back(plugins.create<T>(p));
            if (list.back().object) return list.back().host.get();
            list.pop_back();
            return nullptr;
        };
        using rty::plugins::Kind;
        rty::plugins::PluginHost* host = p.info->kind == Kind::Engine     ? add(g_engines)
                                         : p.info->kind == Kind::Output   ? add(g_outputs)
                                         : p.info->kind == Kind::Detector ? add(g_detectors)
                                                                          : add(g_denoisers);
        if (!host)
            LOG_ERROR(g_log, "plugin %s made no instance", p.name.c_str());
        else {
            std::vector<rty::app::ModelCard> models;  // an engine's catalog: its page is Speech model
            for (size_t i = 0; p.info->kind == Kind::Engine && p.info->models && i < p.info->model_count; ++i) {
                const auto& m = p.info->models[i];
                models.push_back({m.name, m.title ? widen(m.title) : L"", m.description ? widen(m.description) : L"",
                                  m.recommended});
            }
            if (host->page()) {
                auto page = rty::plugins::persisted(*host->page(), host->store(), "settings", g_log);
                if (p.info->kind == Kind::Engine)
                    page.on_change = [inner = page.on_change, hwnd, name = p.name](const std::string& key,
                                                                                   const std::string& value) {
                        inner(key, value);
                        if (key != "device") return;
                        g_engine_device[name] = value;
                        // Engines use it at the next load: while listening that's now, else at the next start.
                        if (!g_pipeline || !g_pipeline->running() || g_input.engine != name) return;
                        g_input_applied = InputChoice{};
                        PostMessageW(hwnd, WM_INPUT_APPLY, 0, 0);
                    };
                debug.add_plugin_page(p.name, page, models);
            } else
                debug.add_model_page(p.name, models);
        }
    }
    // Themes: built-in Light and Dark, then theme files from settings_dir\themes and each plugin's themes folder.
    {
        std::vector<std::wstring> dirs{settings_dir + L"\\themes"};
        for (auto& p : plugins.plugins())
            dirs.push_back(std::filesystem::path(p.path).replace_extension().wstring() + L"\\themes");
        std::vector<std::string> taken{"system", "light", "dark"};
        auto themes = rty::presets::builtin_themes();
        for (auto& t : rty::presets::load(dirs, "theme", taken, g_log)) {
            std::vector<std::string> problems;
            rty::app::palette(rty::presets::resolved(t), &problems);
            for (auto* key : rty::presets::WINDOW_IGNORED) {
                std::string v;
                if (t.ini.get("window", key, v)) problems.push_back(std::string(key) + " can't be set by a theme");
            }
            for (auto& p : problems) LOG_WARN(g_log, "theme %s: %s, ignored", t.id.c_str(), p.c_str());
            themes.push_back(std::move(t));
        }
        debug.set_themes(std::move(themes));
        debug.remember_subtitle_style(settings.get("app", "subtitle_style", "theme"));
        debug.on_subtitle_style = [&settings](const std::string& id) { settings.set("app", "subtitle_style", id); };
        std::string saved = settings.get("app", "theme", "system");
        if (!debug.set_theme(saved)) {
            LOG_WARN(g_log, "saved theme %s not found: following Windows", saved.c_str());
            debug.set_theme("system");
        }
        debug.on_theme_preset = [&settings, &debug](const rty::presets::Preset&) {
            if (settings.get("app", "theme", "system") != debug.theme_id())
                settings.set("app", "theme", debug.theme_id());
        };
    }
    // Outputs: the subtitle first and on, then every output plugin, off until the user turns it on.
    rty::outputs::OnScreenOutput on_screen(
        [hwnd](const std::string& text, size_t settled) {
            g_text = widen(text);
            // Paler means only "these words may still change", which "Waiting for <device>..." isn't.
            const bool status = g_pipeline && g_pipeline->waiting();
            g_settled = status ? g_text.size() : widen(text.substr(0, settled)).size();
            relayout(hwnd);
        },
        [hwnd](bool visible) {
            if (!visible) stop_moving(hwnd, false);
            ShowWindow(hwnd, visible ? SW_SHOWNOACTIVATE : SW_HIDE);
            pointer_gone(hwnd);  // the row comes back once the mouse rests again, the eye alone while hidden
            draw_row(hwnd);
            if (!visible && g_settings && g_settings->get("subtitle", "hidden_before", "") != "1") {
                g_settings->set("subtitle", "hidden_before", "1");  // the first time ever: say where they went
                pill(hwnd, PillKind::Info,
                     "Subtitles hidden. Bring them back with the eye in this corner or the R-TP0 tray icon.");
            }
        },
        g_style);
    g_on_screen = &on_screen;
    SetTimer(hwnd, LINGER_TIMER, 250, nullptr);
    rty::outputs::Router router(g_log);
    router.add("on-screen", "built-in", &on_screen);
    for (auto& o : g_outputs) router.add(o.host->name(), plugins.find(o.host->name())->info->version, o.object.get());
    router.set_enabled("on-screen", true);
    for (auto& row : router.rows())  // as the user left them
        if (settings.has("outputs", row.name))
            router.set_enabled(row.name, settings.get("outputs", row.name, "") == "true");
    router.on_switch = [&settings](const std::string& name, bool on) {
        settings.set("outputs", name, on ? "true" : "false");
    };
    g_router = &router;
    router.proxy = [](const rty::models::Result& r) { return g_streams->proxy(r); };
    router.observe = [](const rty::models::Result& r) { g_streams->observe(r); };
    std::map<std::string, rty::app::OutputLabel> output_labels;  // plain names (Info, #78), not file names
    for (auto& o : g_outputs) {
        const auto* info = plugins.find(o.host->name())->info;
        output_labels[o.host->name()] = {widen(info->display_name ? info->display_name : ""),
                                         widen(info->description ? info->description : "")};
    }
    debug.set_outputs(&router, output_labels);
    rty::app::Pipeline pipeline(hwnd, WM_PIPELINE_RESULT, g_log, dir + L"\\clips");
    g_pipeline = &pipeline;
    pipeline.set_voice(voice_detector());
    {
        wchar_t exe[MAX_PATH];
        GetModuleFileNameW(nullptr, exe, MAX_PATH);
        // Listening isn't kept: it would load a model onto the GPU at every start.
        debug.add_plugin_page(
            "input", rty::plugins::persisted(input_page(hwnd, std::filesystem::path(exe).parent_path(), plugins),
                                             settings, "input", g_log, {"listen"}));
    }
    debug.add_plugin_page("listening",
                          rty::plugins::persisted(rty::pipeline::listening_page(
                                                      [](const rty::audio::CfarConfig& c) {
                                                          std::lock_guard<std::mutex> lock(g_listen_mutex);
                                                          g_listen = c;
                                                          if (g_pipeline)
                                                              g_pipeline->set_config(c);  // live: the detector restarts
                                                      },
                                                      voice_detector() != nullptr),
                                                  settings, "listening", g_log));
    debug.add_plugin_page("shortcuts", rty::plugins::persisted(shortcuts_page(hwnd), settings, "shortcuts", g_log));
    {
        bool test = false;  // tests never touch Windows' real Run key: a test build would start at the next sign-in
        for (int i = 1; i + 1 < argc; ++i) test |= std::wstring(argv[i]) == L"--settings-dir";
        wchar_t exe[MAX_PATH];
        GetModuleFileNameW(nullptr, exe, MAX_PATH);
        debug.set_about({widen(RTY_VERSION), [&plugins, &debug] { return details_text(plugins, debug); },
                         std::filesystem::path(exe).replace_filename(L"THIRD_PARTY_NOTICES.txt").wstring(), dir,
                         test ? L"Software\\R-TP0\\test\\Run" : L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                         L"R-TP0",
                         [] { return widen(g_settings->get("shortcuts", "listen", SHORTCUTS[1].default_combo)); }});
    }
    {
        rty::app::PluginsPage::Setup setup;
        setup.loader = &plugins;
        for (auto& t : debug.themes()) {  // a theme file in a plugin's own folder is that plugin's
            std::filesystem::path dir = std::filesystem::path(t.file).parent_path();
            for (auto& p : plugins.plugins())
                if (p.info && dir == std::filesystem::path(p.path).replace_extension() / L"themes")
                    setup.themes.push_back({t.name, p.name});
        }
        setup.plugins_dir = !plugin_dir.empty() ? plugin_dir : std::wstring(local ? local : L".") + L"\\R-TP0\\plugins";
        setup.in_use = [](const std::string& plugin) {  // other detectors aren't in the chain yet (#66)
            if (plugin == "silero") {
                std::lock_guard<std::mutex> lock(g_listen_mutex);
                return g_listen.by_voice;
            }
            return !g_engines.empty() && plugin == g_settings->get("input", "engine", g_engines[0].host->name());
        };
        debug.set_plugins(std::move(setup));
    }
    debug.select_page(rty::app::page_id::HOME, false);  // what a user comes for first; nothing to go back to
    rty::app::SetupTarget target;
    target.get = page_value;
    target.set = [](const std::string& page, const std::string& key, const std::string& value, std::string& why) {
        std::string reply = g_window->plugin_setting(page + " " + key + " " + value);
        if (reply.rfind("ok ", 0) == 0) return true;
        why = reply.substr(std::min<size_t>(4, reply.size()));
        return false;
    };
    target.output_on = [](const std::string& name) {
        const auto* row = g_router->find(name);
        return row && row->running;
    };
    // As the user's tick on the Outputs page: the list, the router and settings.ini follow.
    target.set_output = [](const std::string& name, bool on) {
        return g_window->output_command(name + (on ? " on" : " off")).rfind("ok ", 0) == 0;
    };
    rty::app::init_setups(target, {settings_dir + L"\\setups"}, g_log);
    for (auto& v : rty::app::resume_setup())
        LOG_INFO(g_log, "Setup %s: %s turned on again", rty::app::current_setup().c_str(), v.c_str());
    g_plugins = &plugins;  // only now: IPC may use the plugins and outputs
    g_commands.reached(rty::app::commands::Stage::Plugins);

    // The tray icon, always there (issue #54): every start shows something, even with the subtitle off.
    std::optional<rty::app::Tray> tray(std::in_place, hwnd, tray_state().tip);
    tray->menu = tray_menu;
    tray->on_pick = [hwnd](const std::string& id) { tray_pick(hwnd, id); };
    tray->on_open = [] { g_window->set_visible(true); };
    tray->quiet = ipc_port() != IPC_PORT;   // a test copy makes no sound
    debug.on_closed = [&tray, &settings] {  // the first close only (#54): say the app still runs, and where it went
        if (settings.get("app", "close_hint_shown", "") == "true") return;
        settings.set("app", "close_hint_shown", "true");
        tray->balloon(rty::lang::text("tray.note_still_running"));
    };
    g_tray = &*tray;
    if (!start_hint.empty()) pill(hwnd, PillKind::Info, start_hint);

    // The first run (issue #81): at the first start, and again from About and help. Tests and tools pass
    // --settings-dir, so it opens by itself only for a real user, or with --first-run.
    rty::app::FirstRunHooks hooks;
    hooks.summary = [] {
        std::wstring source = g_input.source == DEFAULT_SOURCE ? L"Sound on this PC" : widen(g_input.source);
        // The languages as the engine's page names them: "Find out by itself → English".
        for (auto& e : g_engines) {
            const auto* page = e.host->name() == g_input.engine ? e.host->page() : nullptr;
            if (!page) continue;
            std::string language, translate;
            for (auto& f : page->fields) {
                std::string value = e.host->store().get("settings", f.key, f.default_value);
                if (f.key == "translate") translate = value;
                if (f.key != "language") continue;
                language = value;
                for (size_t i = 0; i < f.choices.size() && i < f.choice_labels.size(); ++i)
                    if (f.choices[i] == value) language = f.choice_labels[i];
            }
            if (!language.empty()) source += L" · " + widen(language) + (translate == "false" ? L"" : L" → English");
        }
        std::string model = g_input.model.substr(0, g_input.model.find(" ("));  // the label without its size
        for (auto& c : rty::plugins::model_catalog(*g_plugins, g_model_dirs))   // its card's name: "Balanced"
            if (c.info->title && model_choice(c.info->name) == g_input.model) model = c.info->title;
        return model.empty() ? source : source + L" · " + widen(model) + L" model";
    };
    hooks.scene = [](int w, int h) {
        return g_window->preview(w, h, L"Where did you leave the map? We need to get to the bridge before the storm.");
    };
    hooks.sources = [] {  // the default output, then each device through WASAPI (the other drivers list them again)
        std::vector<rty::app::FirstRunSource> out{{DEFAULT_SOURCE, L"Sound on this PC", false, true, std::nullopt}};
        for (auto& [id, d] : g_sources)  // the devices Home's Sound lists (source_choices())
            if (d.driver == rty::audio::Driver::Wasapi) out.push_back({id, widen(d.name), !d.output, false, d});
        return out;
    };
    hooks.source = [] { return g_input.source.empty() ? std::string(DEFAULT_SOURCE) : g_input.source; };
    hooks.set_source = [](const std::string& id) { g_window->plugin_setting("input source " + id); };
    hooks.default_output = [] { return widen(g_default_output); };
    // The engine's language settings, those Home shows too (Whisper: People speak, Show subtitles in).
    hooks.languages = [] {
        std::vector<rty::app::FirstRunChoice> out;
        for (auto& e : g_engines) {
            const auto* page = e.host->name() == g_input.engine ? e.host->page() : nullptr;
            for (size_t i = 0; page && i < page->fields.size(); ++i) {
                const auto& f = page->fields[i];
                if (!f.primary || f.type != rty::plugins::Field::Type::Choice) continue;
                rty::app::FirstRunChoice c{f.key,
                                           widen(f.label),
                                           widen(f.description),
                                           f.choices,
                                           {},
                                           e.host->store().get("settings", f.key, f.default_value)};
                for (size_t k = 0; k < f.choices.size(); ++k)
                    c.labels.push_back(widen(k < f.choice_labels.size() ? f.choice_labels[k] : f.choices[k]));
                out.push_back(std::move(c));
            }
        }
        return out;
    };
    hooks.set_language = [](const std::string& key, const std::string& value) {
        g_window->plugin_setting(g_input.engine + " " + key + " " + value);
    };
    hooks.listening = [] { return g_input.listen; };
    hooks.toggle_listening = [] { run_shortcut("listen"); };
    hooks.models = [] {
        std::vector<rty::app::FirstRunModel> out, all;
        for (auto& c : rty::plugins::model_catalog(*g_plugins, g_model_dirs)) {
            if (c.engine != g_input.engine) continue;
            std::string file = c.info->url;
            file = file.substr(file.rfind('/') + 1);
            std::error_code ec;
            bool on_disk = !c.path.empty() || std::filesystem::exists(g_models_dir + L"\\" + widen(file), ec);
            rty::app::FirstRunModel m{c.info->name,           widen(c.info->name), L"",
                                      c.info->download_bytes, c.info->vram_bytes,  on_disk,
                                      c.info->recommended};
            all.push_back(m);
            if (!c.info->title) continue;  // the Speech model page's "More models"
            m.card = widen(c.info->title);
            m.description = widen(c.info->description ? c.info->description : "");
            out.push_back(m);
        }
        std::sort(out.begin(), out.end(), [](auto& a, auto& b) { return a.download_bytes < b.download_bytes; });
        return out.empty() ? all : out;
    };
    hooks.gpu = [] { return rty::gpu_info(); };
    hooks.model = [] {
        for (auto& c : rty::plugins::model_catalog(*g_plugins, g_model_dirs))
            if (model_choice(c.info->name) == g_input.model) return std::string(c.info->name);
        return std::string();
    };
    hooks.set_model = [](const std::string& name) {
        std::string choice = model_choice(name);
        if (!choice.empty()) g_window->plugin_setting("input model " + choice);
    };
    hooks.download = [hwnd](const std::string& name) {
        for (auto& c : g_catalog)
            if (c.name == name) {
                g_window->plugin_setting("input model " + c.label);
                return start_fetch(hwnd, c);
            }
        return false;
    };
    hooks.download_state = [] {
        std::lock_guard<std::mutex> lock(g_fetch_mutex);
        return g_fetch_state;
    };
    hooks.cancel_download = [hwnd] { cancel_fetch(hwnd); };
    hooks.listen_keys = [&settings] { return settings.get("shortcuts", "listen", default_keys("listen")); };
    hooks.done = [&settings](bool skipped) {
        settings.set("app", "first_run", "done");
        LOG_INFO(g_log, "First run %s", skipped ? "skipped" : "finished");
    };
    rty::app::FirstRun first_run(inst, debug.fonts(), debug.colors(), std::move(hooks));
    g_first_run = &first_run;
    auto theme = debug.on_theme;  // the debug window's, if any
    debug.on_theme = [theme, &first_run](const rty::app::Palette& p) {
        if (theme) theme(p);
        first_run.set_palette(p);
    };
    debug.on_run_setup = [&first_run] { first_run.show(); };
    // Report a problem: Copy details' text goes with it; Home's open warning too, once #111 keeps it.
    rty::app::ReportWindow report(inst, debug.fonts(), debug.colors(),
                                  {RTY_VERSION, [] { return report_details(); }, [] { return std::wstring(); }});
    g_report = &report;
    g_commands.reached(rty::app::commands::Stage::Tray);  // the tray, the first run and Report a problem are there
    auto theme2 = debug.on_theme;
    debug.on_theme = [theme2, &report](const rty::app::Palette& p) {
        if (theme2) theme2(p);
        report.set_palette(p);
    };
    debug.on_report = [&report, &debug] { report.show(debug.hwnd()); };
    bool tools = false, asked = false;
    for (int i = 1; i < argc; ++i) {
        tools = tools || std::wstring(argv[i]) == L"--settings-dir";
        asked = asked || std::wstring(argv[i]) == L"--first-run";
    }
    if (asked || (!tools && !settings.has("app", "first_run"))) first_run.show();

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (first_run.translate(msg)) continue;
        if (report.translate(msg)) continue;
        if (debug.translate(msg)) continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    LOG_INFO(g_log, "quitting");  // up to "exiting": a hang in between is one at quit (#162)
    g_commands.closing();
    // Nothing of the app stays on the screen while the rest ends.
    g_tray = nullptr;
    tray.reset();
    for (HWND w : {debug.hwnd(), first_run.hwnd(), report.hwnd(), debug_window ? debug_window->hwnd() : nullptr})
        if (w) ShowWindow(w, SW_HIDE);
    g_first_run = nullptr;
    for (size_t i = 0; i < std::size(SHORTCUTS); ++i) UnregisterHotKey(hwnd, (int)i + 1);
    // Plugin code goes away with the Loader at the end of this scope: everything that calls into it goes first.
    KillTimer(hwnd, LINGER_TIMER);
    g_device_watch = nullptr;
    g_on_screen = nullptr;
    g_fetch_stop = true;  // a download in progress gives up; the next one goes on there
    if (g_fetch.joinable()) g_fetch.join();
    pipeline.stop();
    first_run.stop_meters();
    debug.set_outputs(nullptr);
    router.on_switch = nullptr;  // quitting isn't the user turning outputs off
    router.stop_all();           // a transcript is written to its end
    // The engine can't be interrupted, in a clip or in a load, and a slow one takes half a minute: meanwhile R-TP0
    // couldn't be started again. Everything is saved by now, so Windows ends it and frees the graphics memory.
    // The same for a device that Windows' audio service is slow to close (#178).
    auto engine_busy = [&pipeline] { return g_load_busy || !pipeline.wait_idle(0); };
    auto audio_busy = [] { return !rty::audio::CaptureWorker::all_idle(); };
    for (auto end = std::chrono::steady_clock::now() + std::chrono::seconds(2);
         (engine_busy() || audio_busy()) && std::chrono::steady_clock::now() < end;)
        Sleep(10);
    if (engine_busy() || audio_busy()) {
        LOG_INFO(g_log, "exiting without waiting for %s", engine_busy() ? "the engine" : "Windows' audio service");
        TerminateProcess(GetCurrentProcess(), 0);
    }
    if (g_load.joinable()) g_load.join();
    g_pipeline = nullptr;
    g_router = nullptr;
    debug.clear_plugin_pages();
    g_outputs.clear();
    g_detectors.clear();
    g_denoisers.clear();
    g_engines.clear();
    g_plugins = nullptr;
    LOG_INFO(g_log, "exiting");
    DeleteObject(g_image.bitmap);
    Gdiplus::GdiplusShutdown(gdiplus);
    return 0;
}
