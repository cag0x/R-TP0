// The subtitle on screen: its place, moving it, its buttons.
#include <cstdlib>
#include "app_test.h"

using app_test::send;
using app_test::start_app;
using app_test::tmp;

/// Waits up to 3 s for the subtitle's state to contain what's wanted: the buttons wait 500 ms for the mouse to rest,
/// then fade in on 15 ms timers, which a busy machine stretches.
/// @param want What the reply to `subtitle` must contain.
static void wait_subtitle(const std::string& want) {
    std::string got = app_test::wait_reply_has("subtitle", want, 3000);
    TEST_ASSERT_TRUE_MESSAGE(got.find(want) != std::string::npos, ("want " + want + " in " + got).c_str());
}

// #239: a subtitle of two paragraphs puts a line break into `state`'s reply. It goes out as \n, so the reply stays one
// line and the next command on the same connection gets its own reply, not the rest of this one.
RTY_APP_TEST(test_reply_with_line_break) {
    start_app("reply-break");
    EXPECT("ok", "text a\\nb");
    uintptr_t c = ipc_open("state");
    std::string first, second;
    ipc_read(c, first, 2000);
    ipc_write(c, "ping");
    ipc_read(c, second, 2000);
    ipc_close(c);
    TEST_ASSERT_TRUE_MESSAGE(second == "ok pong", ("state: " + first + " | then ping: " + second).c_str());
    TEST_ASSERT_TRUE_MESSAGE(first.find("text=a\\nb") != std::string::npos, first.c_str());
}

// The Windows 10 paths (SPEC §5b), forced on any Windows with --compat win10: Segoe UI, MDL2 Assets, a flat frame.
RTY_APP_TEST(test_compat_win10) {
    start_app("win10", false, L"test-plugins", L"--compat win10");
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok text_font=Segoe UI | icon_font=Segoe MDL2 Assets | frame=flat", "shell");
    EXPECT("ok", "screenshot settings " + tmp("app-win10.png"));
    EXPECT("ok", "pill clear");  // the start hint
    EXPECT("ok", "pill progress 0.42 Downloading the speech model · 42% · about 2 minutes left");
    // With Settings in front the pill leaves progress out (it shows it itself), but Windows won't let a test bring
    // a window to the front: that's a human step. Hidden, the pill shows it.
    EXPECT_HAS("ok settings=hidden", "settings hide");
    Sleep(700);  // the pill looks at the window in front twice a second
    EXPECT_HAS("progress=42% shown=1", "pill");
    EXPECT("ok", "screenshot pill " + tmp("pill-progress-win10.png"));
    EXPECT("ok", "text Hello there");
    EXPECT("ok", "subtitle hover settings");  // the buttons in Segoe MDL2 Assets
    wait_subtitle("buttons=shown hot=settings");
    Sleep(300);
    EXPECT("ok", "screenshot buttons " + tmp("buttons-win10.png"));
}

// A place saved before the app was DPI aware is in pixels at 100 %: scaled once to real ones (here 150 %, --dpi 144).
RTY_APP_TEST(test_place_migrates) {
    std::wstring dir = app_test::build_dir() + L"\\tmp\\app-migrate";
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
    std::filesystem::create_directories(dir, ec);
    app_test::write_file(dir + L"\\settings.ini", "[subtitle]\nx=100\ny=200\nwidth=400\n");
    start_app("migrate", true, L"test-plugins", L"--dpi 144");
    EXPECT_HAS("x=150 y=300 width=600", "subtitle");
    EXPECT("ok", "quit");
    TEST_ASSERT_EQUAL(0, app_test::wait_exit(10000));
    start_app("migrate", true, L"test-plugins", L"--dpi 144");  // once only
    EXPECT_HAS("x=150 y=300 width=600", "subtitle");
}

RTY_APP_TEST(test_moving_the_subtitle) {
    start_app("place");
    EXPECT("ok settings=hidden", "settings hide");
    std::smatch m;
    std::string place = send("subtitle");
    TEST_ASSERT_TRUE_MESSAGE(std::regex_search(place, m, std::regex(R"(x=(-?\d+) y=(-?\d+) width=(\d+))")),
                             place.c_str());
    int x = std::atoi(m[1].str().c_str()), y = std::atoi(m[2].str().c_str()), w = std::atoi(m[3].str().c_str());
    auto hit = [](int hx, int hy) { return "subtitle hit " + std::to_string(hx) + " " + std::to_string(hy); };
    EXPECT("ok through", hit(x + w / 2, y + 10));  // locked: a click goes to the window below
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok through", hit(x + w / 2, y + 10));  // the settings window alone doesn't unlock it
    EXPECT_HAS("editing=1", "subtitle move");      // the Subtitles page's Move, the tray's "Move subtitles"
    EXPECT_HAS("keys=1", "subtitle");              // it holds Esc and Enter while moving...
    EXPECT("ok move", hit(x + w / 2, y + 10));
    EXPECT("ok left", hit(x + 2, y + 10));
    EXPECT("ok right", hit(x + w - 2, y + 10));
    EXPECT("ok", "screenshot subtitle " + tmp("app-move-mode.png"));
    EXPECT("ok", "screenshot movebar " + tmp("app-move-bar.png"));
    EXPECT("err width under 200", "subtitle place 100 100 50");
    EXPECT_HAS("x=120 y=140 width=640", "subtitle place 120 140 640");
    EXPECT_HAS("x=" + std::to_string(x) + " y=" + std::to_string(y) + " ", "subtitle key esc");  // Esc: back...
    EXPECT_HAS("editing=0", "subtitle");  // ...where move mode began, and out of it
    EXPECT_HAS("keys=0", "subtitle");     // ...and lets them go
    EXPECT("err the movebar window is hidden", "screenshot movebar " + tmp("app-move-bar.png"));
    EXPECT("ok", "tray menu move");
    EXPECT_HAS("editing=1", "subtitle");
    EXPECT_HAS("x=120 y=140 width=640", "subtitle place 120 140 640");
    EXPECT_HAS("editing=0", "subtitle key enter");  // Enter: Done, the new place kept
    EXPECT_HAS("x=120 y=140 width=640", "subtitle");
    EXPECT_HAS("editing=1", "subtitle move");
    EXPECT_HAS("x=" + std::to_string(x) + " y=" + std::to_string(y) + " ", "subtitle reset");  // the first place...
    EXPECT_HAS("x=120 y=140 width=640", "subtitle cancel");  // ...undone by Esc, like any move
    EXPECT("ok", "quit");
    TEST_ASSERT_EQUAL(0, app_test::wait_exit(10000));
    start_app("place", true);
    EXPECT("ok x=120 y=140 width=640", "subtitle");  // kept
}

// The buttons on the subtitle (#54): the subtitle never takes the focus and lets clicks through; resting on it
// 500 ms ghosts Move, Settings and the eye; only a press and a release on a button shown in full click it; the eye
// is the tray's "Subtitles on screen", and its spot stays while they're hidden; move mode untouched for 30 s
// cancels.
RTY_APP_TEST(test_subtitle_buttons) {
    start_app("buttons");
    EXPECT("ok settings=hidden", "settings hide");
    EXPECT("ok", "text Hello there");
    std::smatch m;
    std::string place = send("subtitle");
    TEST_ASSERT_TRUE_MESSAGE(
        std::regex_search(place, m, std::regex(R"(x=(-?\d+) y=(-?\d+) width=(\d+).* box=(\d+)-(\d+))")), place.c_str());
    // The button sits at the box's corner (the box hugs the text, #54 S5); the window's edge stays the resize edge.
    int x = std::atoi(m[1].str().c_str()), y = std::atoi(m[2].str().c_str()), w = std::atoi(m[3].str().c_str());
    int box_right = std::atoi(m[5].str().c_str());
    TEST_ASSERT_TRUE_MESSAGE(box_right > 0 && box_right <= w, place.c_str());
    auto at = [](int px, int py) { return std::to_string(px) + " " + std::to_string(py); };
    // The row sits right of the box, top-aligned, 8 px away (greta): Move's middle.
    std::string middle = at(x + w / 2, y + 16), move = at(x + box_right + 8 + 16, y + 16);
    EXPECT_HAS("through=1 noactivate=1", "subtitle");  // a click neither activates it nor stops at it
    EXPECT("ok through", "subtitle hit " + middle);
    TEST_ASSERT_TRUE_MESSAGE(send("subtitle under " + middle).rfind("ok rty-", 0) != 0,
                             "a click over the subtitle reaches the window below");
    EXPECT_HAS("buttons=hidden hot=- side=right", "subtitle hover");
    EXPECT("ok through", "subtitle hit " + move);  // not before 500 ms: a click there still goes to the game
    EXPECT("ok ignored", "subtitle press move");
    wait_subtitle("buttons=shown hot=-");
    EXPECT("ok", "screenshot buttons " + tmp("buttons-ghost.png"));
    EXPECT("ok ignored", "subtitle click move");  // a ghost: nothing
    EXPECT_HAS("editing=0", "subtitle");
    EXPECT("ok Move or resize the subtitles", "subtitle tip move");
    EXPECT("ok Open settings", "subtitle tip settings");
    EXPECT("ok Hide subtitles", "subtitle tip eye");
    EXPECT_HAS("hot=move", "subtitle hover move");
    Sleep(300);  // Move fades to full in 100 ms
    EXPECT("ok move", "subtitle hit " + move);
    EXPECT("ok", "screenshot buttons " + tmp("buttons-move-full.png"));
    EXPECT("ok", "screenshot inplace " + tmp("buttons-short-in-place.png"));
    EXPECT("ok pressed", "subtitle press move");
    EXPECT("ok ignored", "subtitle release settings");  // a drag off the button: nothing
    EXPECT_HAS("editing=0", "subtitle");
    EXPECT("ok clicked", "subtitle click move");
    EXPECT_HAS("editing=1 highlight=1 buttons=hidden", "subtitle");  // move mode; the buttons give way
    EXPECT_HAS("through=0", "subtitle");                             // now the box takes the mouse
    EXPECT("ok rty-subtitle", "subtitle under " + middle);
    EXPECT_HAS("x=120 y=140", "subtitle place 120 140 640");
    EXPECT_HAS("editing=0", "subtitle idle");                                            // untouched 30 s: cancelled...
    EXPECT_HAS("x=" + std::to_string(x) + " y=" + std::to_string(y) + " ", "subtitle");  // ...and back
    EXPECT_LOG("move mode untouched for 30 s");
    EXPECT("ok", "subtitle hover settings");
    wait_subtitle("buttons=shown hot=settings");
    Sleep(300);
    EXPECT("ok clicked", "subtitle click settings");
    EXPECT_HAS("settings=visible", "state");
    EXPECT("ok settings=hidden", "settings hide");

    // The eye hides them, as the tray does; the first time ever, the pill says where they went.
    EXPECT("ok", "pill clear");
    EXPECT_HAS("hot=eye", "subtitle hover eye");
    Sleep(300);
    EXPECT("ok clicked", "subtitle click eye");
    EXPECT_HAS("visible=0", "state");
    EXPECT_HAS("| Subtitles on screen |", "tray menu");
    EXPECT(
        "ok kind=info text=Subtitles hidden. Bring them back with the eye in this corner or the R-TP0 tray icon. "
        "shown=1",
        "pill");
    EXPECT_HAS("buttons=hidden", "subtitle leave");
    EXPECT("ok through", "subtitle hit " + move);  // hidden: everything goes through...
    EXPECT("ok", "subtitle hover eye");            // ...but resting on the eye's spot shows it
    wait_subtitle("buttons=shown hot=eye");
    Sleep(300);
    EXPECT("ok", "screenshot buttons " + tmp("buttons-hidden-eye.png"));
    EXPECT("ok", "screenshot inplace " + tmp("buttons-hidden-in-place.png"));
    EXPECT("ok Show subtitles", "subtitle tip eye");
    EXPECT("ok clicked", "subtitle click eye");
    EXPECT_HAS("visible=1", "state");
    EXPECT_HAS("| [x] Subtitles on screen |", "tray menu");
    EXPECT("ok", "subtitle leave");
    EXPECT("ok", "pill clear");
    EXPECT("ok", "tray menu subtitle");  // hidden again, from the tray: no second pill
    EXPECT_HAS("visible=0", "state");
    EXPECT("ok none", "pill");
    EXPECT("ok", "tray menu subtitle");

    // A long line; then at the screen's right edge the row goes left of the box.
    EXPECT("ok", "text The quick brown fox jumps over the lazy dog, and then it runs far away again, past the river.");
    EXPECT("ok", "subtitle hover");
    wait_subtitle("buttons=shown hot=- side=right");
    EXPECT("ok", "screenshot inplace " + tmp("buttons-long-in-place.png"));
    int screen = 2 * x + w;  // rty::place::first(): 60 % of the screen's width, centered
    EXPECT_HAS("width=640", "subtitle place " + std::to_string(screen - 640) + " 200 640");
    EXPECT_HAS("side=left", "subtitle");
    EXPECT("ok", "screenshot inplace " + tmp("buttons-left-in-place.png"));
    EXPECT("ok", "subtitle leave");
    EXPECT("err no button close", "subtitle click close");
}

// A drag snaps the subtitle's center and edges to the anchor lines and holds it there for SNAP_REACH (10 px); Alt
// (free) doesn't snap. A place on a line is saved against the line and comes back from it.
RTY_APP_TEST(test_sticky_anchors) {
    start_app("anchors");
    EXPECT("ok settings=visible", "settings show");
    std::smatch m;
    std::string place = send("subtitle");
    TEST_ASSERT_TRUE_MESSAGE(std::regex_search(place, m, std::regex(R"(width=(\d+))")), place.c_str());
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN), w = std::atoi(m[1].str().c_str());
    int cx = (int)std::lround(sw * 0.5) - w / 2, top = (int)std::lround(sh * 0.4);  // centered, top on the 2/5 line
    auto drag = [](int x, int y, const char* extra = "") {
        return "subtitle drag " + std::to_string(x) + " " + std::to_string(y) + extra;
    };
    auto at = [](int x, int y) { return "ok x=" + std::to_string(x) + " y=" + std::to_string(y) + " "; };
    EXPECT(at(cx, top), drag(cx + 4, top - 3));  // pulled onto the center and the 2/5 line
    EXPECT_HAS("anchor_x=0.5000:center anchor_y=0.4000:start", "subtitle");
    EXPECT("ok", "screenshot anchors " + tmp("app-anchors.png"));
    EXPECT(at(cx, top), drag(cx + 6, top));  // sticky: a small pull stays (8 px reach at 100 %)
    // A slow pull, 1 px at a time, as the mouse sends it: it stays, then lets go past the reach (0.1.0 trapped it:
    // each step started from the snapped place, so it never got further than one step from the line).
    std::string last;
    for (int dx = 1; dx <= 30; ++dx) last = send(drag(cx + dx, top));
    TEST_ASSERT_EQUAL_STRING_MESSAGE(at(cx + 30, top).c_str(), last.substr(0, at(cx + 30, top).size()).c_str(),
                                     last.c_str());
    EXPECT(at(cx + 40, top), drag(cx + 40, top));  // a deliberate one leaves
    EXPECT_HAS("anchor_x=free", "subtitle");
    EXPECT(at(cx + 4, top), drag(cx + 4, top, " free"));  // Alt: no snapping
    EXPECT(at(cx, top), drag(cx + 4, top));
    EXPECT("ok", "subtitle drop");
    EXPECT("err the anchors window is hidden", "screenshot anchors " + tmp("app-anchors.png"));
    EXPECT("ok", "quit");
    TEST_ASSERT_EQUAL(0, app_test::wait_exit(10000));
    std::wstring ini = app_test::g_settings + L"\\settings.ini";
    std::string text = app_test::read_file(ini);
    TEST_ASSERT_TRUE_MESSAGE(std::regex_search(text, std::regex("\nanchor_x=0.500000 -" + std::to_string(w / 2))),
                             "settings.ini has the anchor");
    // A saved x that disagrees (another resolution) gives way to the line.
    app_test::write_file(ini, std::regex_replace(text, std::regex("\nx=[^\r\n]*"), "\nx=7"));
    start_app("anchors", true);
    EXPECT(at(cx, top), "subtitle");
}
