#include "ipc.h"
#include "logging.h"
#include <shellapi.h>
#include <cstdio>
#include <string>

static const int HOTKEY_ID = 1;
static const UINT_PTR QUIT_TIMER = 1;
static std::wstring g_text = L"hello world";
static const rty::logging::Logger g_log("App");

static std::wstring widen(const std::string& s) {
    std::wstring w(MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), (int)w.size());
    return w;
}

static std::string narrow(const std::wstring& w) {
    std::string s(WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), s.data(), (int)s.size(), nullptr, nullptr);
    return s;
}

static const char* console_state() {
    HWND con = GetConsoleWindow();
    return !con ? "none" : IsWindowVisible(con) ? "visible" : "hidden";
}

static void toggle_console() {
    HWND con = GetConsoleWindow();
    if (!con) {
        AllocConsole();
        SetConsoleOutputCP(CP_UTF8);
        freopen("CONOUT$", "w", stdout);
        setvbuf(stdout, nullptr, _IONBF, 0);
        // Closing a console window kills the whole process, so remove its close button.
        DeleteMenu(GetSystemMenu(GetConsoleWindow(), FALSE), SC_CLOSE, MF_BYCOMMAND);
        LOG_INFO(g_log, "console open (Ctrl+Alt+U hides it, Esc on the subtitle quits), log level: %s",
                 rty::logging::level_name(rty::logging::level()));
        return;
    }
    ShowWindow(con, IsWindowVisible(con) ? SW_HIDE : SW_SHOW);
}

// Handles one IPC command on the UI thread. Returns the reply line.
static std::string handle_command(HWND hwnd, const std::string& line) {
    size_t sp = line.find(' ');
    std::string name = line.substr(0, sp);
    std::string arg = sp == std::string::npos ? "" : line.substr(sp + 1);

    if (name == "ping") return "ok pong";
    if (name == "text") {
        g_text = widen(arg);
        InvalidateRect(hwnd, nullptr, TRUE);
        return "ok";
    }
    if (name == "console") {
        toggle_console();
        return std::string("ok console=") + console_state();
    }
    if (name == "state") {
        RECT r;
        GetWindowRect(hwnd, &r);
        bool topmost = GetWindowLongW(hwnd, GWL_EXSTYLE) & WS_EX_TOPMOST;
        char buf[160];
        std::snprintf(buf, sizeof buf, "ok visible=%d topmost=%d rect=%ld,%ld,%ld,%ld console=%s text=",
                      (int)IsWindowVisible(hwnd), (int)topmost, r.left, r.top, r.right - r.left,
                      r.bottom - r.top, console_state());
        return buf + narrow(g_text);  // text last: it may contain spaces
    }
    if (name == "log-level") {  // no argument: report the current level
        rty::logging::Level level;
        if (!arg.empty()) {
            if (!rty::logging::level_from_name(arg, level)) return "err unknown log level: " + arg;
            rty::logging::set_level(level);
        }
        return std::string("ok log-level=") + rty::logging::level_name(rty::logging::level());
    }
    if (name == "verbosity") {  // no argument: report the current verbosity
        if (!arg.empty()) {
            if (arg.size() != 1 || arg[0] < '0' || arg[0] > '0' + rty::logging::MAX_VERBOSITY)
                return "err verbosity must be 0-" + std::to_string(rty::logging::MAX_VERBOSITY);
            rty::logging::set_verbosity(arg[0] - '0');
        }
        return "ok verbosity=" + std::to_string(rty::logging::verbosity());
    }
    if (name == "quit") {
        // shortcut: quit after 200 ms so the reply gets sent first; fine for a local socket.
        SetTimer(hwnd, QUIT_TIMER, 200, nullptr);
        return "ok";
    }
    return "err unknown command: " + name;
}

static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_IPC_COMMAND: {
        auto* cmd = (IpcCommand*)lp;
        cmd->reply = handle_command(hwnd, cmd->line);
        return 0;
    }
    case WM_HOTKEY:
        if (wp == HOTKEY_ID) toggle_console();
        return 0;
    case WM_TIMER:
        if (wp == QUIT_TIMER) DestroyWindow(hwnd);
        return 0;
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) DestroyWindow(hwnd);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        FillRect(dc, &rc, (HBRUSH)GetStockObject(BLACK_BRUSH));
        HFONT font = CreateFontW(36, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                                 CLEARTYPE_QUALITY, 0, L"Segoe UI");
        HGDIOBJ old = SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        DrawTextW(dc, g_text.c_str(), -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        DeleteObject(SelectObject(dc, old));
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// `rty-translate.exe --send <command...>`: send one command to the running instance, print the reply.
// Exit code: 0 reply "ok...", 1 reply "err...", 2 no running instance.
static int send_mode(int argc, wchar_t** argv) {
    std::wstring line;
    for (int i = 2; i < argc; ++i) line += (i > 2 ? L" " : L"") + std::wstring(argv[i]);
    std::string reply;
    if (!ipc_send(narrow(line), reply)) reply = "err no running instance";
    reply += "\n";
    DWORD n;
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), reply.data(), (DWORD)reply.size(), &n, nullptr);
    return reply.rfind("ok", 0) == 0 ? 0 : reply.find("no running instance") != std::string::npos ? 2 : 1;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int) {
    int argc;
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argc >= 3 && std::wstring(argv[1]) == L"--send") return send_mode(argc, argv);

    WNDCLASSW wc{};
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"rty-subtitle";
    RegisterClassW(&wc);

    // Subtitle bar: bottom center of the primary monitor.
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
    int w = sw * 6 / 10, h = 80;
    HWND hwnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TOOLWINDOW,
                                wc.lpszClassName, L"rty-translate", WS_POPUP,
                                (sw - w) / 2, sh - h - sh / 10, w, h,
                                nullptr, nullptr, inst, nullptr);
    if (!hwnd) return 1;
    SetLayeredWindowAttributes(hwnd, 0, 200, LWA_ALPHA);  // semi-transparent box
    ShowWindow(hwnd, SW_SHOWNOACTIVATE);

    if (!ipc_serve(hwnd, g_log)) return 3;  // port taken: another instance is already running

    // Only now, as the single running instance: opening the run log wipes the previous run's.
    const wchar_t* local = _wgetenv(L"LOCALAPPDATA");
    std::wstring dir = std::wstring(local ? local : L".") + L"\\rty-translate";
    CreateDirectoryW(dir.c_str(), nullptr);
    if (!rty::logging::open_file(dir + L"\\run.log")) {
        MessageBoxW(hwnd, (L"Can't write the log file in " + dir).c_str(), L"rty-translate", MB_ICONWARNING);
    }
    LOG_INFO(g_log, "started, IPC on 127.0.0.1:%d", IPC_PORT);

    if (!RegisterHotKey(hwnd, HOTKEY_ID, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'U')) {
        LOG_WARN(g_log, "Ctrl+Alt+U is already taken by another app");
        MessageBoxW(hwnd, L"Ctrl+Alt+U is already taken by another app.", L"rty-translate", MB_ICONWARNING);
    }

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    UnregisterHotKey(hwnd, HOTKEY_ID);
    LOG_INFO(g_log, "exiting");
    return 0;
}
