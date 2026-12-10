/// @file
/// Implementation of rty/app/ipc.h.
/// @ingroup app
#include "rty/app/ipc.h"
#include <winsock2.h>
#include <bcrypt.h>
#include <cstdio>
#include <filesystem>
#include <thread>

/// Where the token is kept, the folder made if needed.
/// @return `%LOCALAPPDATA%\R-TP0\ipc-token`.
static std::wstring token_path() {
    const wchar_t* local = _wgetenv(L"LOCALAPPDATA");
    std::wstring dir = std::wstring(local ? local : L".") + L"\\R-TP0";
    std::error_code ec;
    std::filesystem::create_directory(dir, ec);
    return dir + L"\\ipc-token";
}

/// The running app's token, for the client.
/// @return The token; "" if there's none.
static std::string read_token() {
    char buf[80] = "";
    if (FILE* f = _wfopen(token_path().c_str(), L"rb")) {
        size_t n = fread(buf, 1, sizeof buf - 1, f);
        buf[n] = 0;
        fclose(f);
    }
    return buf;
}

/// A new random token for this run, written where only this user can read it.
/// @return The token, 64 hex digits.
static std::string new_token() {
    unsigned char bytes[32];
    BCryptGenRandom(nullptr, bytes, sizeof bytes, BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    std::string hex;
    char b[3];
    for (unsigned char c : bytes) std::snprintf(b, sizeof b, "%02x", c), hex += b;
    if (FILE* f = _wfopen(token_path().c_str(), L"wb")) {
        fwrite(hex.data(), 1, hex.size(), f);
        fclose(f);
    }
    return hex;
}

/// The IPC address.
/// @return 127.0.0.1, port IPC_PORT.
static sockaddr_in loopback() {
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(IPC_PORT);
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    return a;
}

/// Starts Winsock 2.2.
/// @return True if it started.
static bool wsa_init() {
    WSADATA d;
    return WSAStartup(MAKEWORD(2, 2), &d) == 0;
}

/// Reads one '\\n'-terminated line.
/// @param s The socket.
/// @param out Gets the line, without the line break.
/// @return False when the peer closed before a full line.
static bool read_line(SOCKET s, std::string& out) {
    out.clear();
    char c;
    while (recv(s, &c, 1, 0) == 1) {
        if (c == '\n') return true;
        if (c != '\r') out += c;
    }
    return false;
}

/// Sends all of data, or as much as the socket takes before it fails.
/// @param s The socket.
/// @param data The bytes.
static void send_all(SOCKET s, const std::string& data) {
    for (size_t sent = 0; sent < data.size();) {
        int n = send(s, data.data() + sent, (int)(data.size() - sent), 0);
        if (n <= 0) return;
        sent += n;
    }
}

bool ipc_serve(HWND ui, const rty::logging::Logger& parent) {
    if (!wsa_init()) return false;
    SOCKET ls = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in a = loopback();
    if (ls == INVALID_SOCKET || bind(ls, (sockaddr*)&a, sizeof a) != 0 || listen(ls, 4) != 0) {
        closesocket(ls);
        return false;
    }
    rty::logging::Logger log("Ipc", parent);
    std::string token = new_token();  // only now: we're the running instance
    std::thread([ls, ui, log, token] {
        for (;;) {
            SOCKET c = accept(ls, nullptr, nullptr);
            if (c == INVALID_SOCKET) continue;
            IpcCommand cmd;
            if (!read_line(c, cmd.line) || cmd.line != "token " + token) {
                LOG_WARN(log, "a connection without the right token was refused");
                send_all(c, "err bad token\n");
                closesocket(c);
                continue;
            }
            while (read_line(c, cmd.line)) {
                cmd.reply = "err app is closing";
                SendMessageW(ui, WM_IPC_COMMAND, 0, (LPARAM)&cmd);  // runs on the UI thread, blocks until handled
                LOG_DEBUG(log, "%s  ->  %s", cmd.line.c_str(), cmd.reply.c_str());
                send_all(c, cmd.reply + "\n");
            }
            closesocket(c);
        }
    }).detach();
    return true;
}

bool ipc_send(const std::string& line, std::string& reply) {
    if (!wsa_init()) return false;
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in a = loopback();
    bool ok = s != INVALID_SOCKET && connect(s, (sockaddr*)&a, sizeof a) == 0;
    if (ok) {
        send_all(s, "token " + read_token() + "\n" + line + "\n");
        ok = read_line(s, reply);
    }
    closesocket(s);
    return ok;
}
