/// @file
/// Implementation of rty/app/ipc.h.
/// @ingroup app
#include "rty/app/ipc.h"
#include <winsock2.h>
#include <mstcpip.h>
#include <bcrypt.h>
#include <cstdio>
#include <filesystem>
#include <thread>

static unsigned short g_port = IPC_PORT;  ///< ipc_set_port()

void ipc_set_port(unsigned short port) { g_port = port; }
unsigned short ipc_port() { return g_port; }

/// Where the token is kept, the folder made if needed.
/// @return `%LOCALAPPDATA%\R-TP0\ipc-token`, or `ipc-token-<port>` off the default port.
static std::wstring token_path() {
    const wchar_t* local = _wgetenv(L"LOCALAPPDATA");
    std::wstring dir = std::wstring(local ? local : L".") + L"\\R-TP0";
    std::error_code ec;
    std::filesystem::create_directory(dir, ec);
    return dir + L"\\ipc-token" + (g_port == IPC_PORT ? L"" : L"-" + std::to_wstring(g_port));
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
/// @return 127.0.0.1, port ipc_port().
static sockaddr_in loopback() {
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(g_port);
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    return a;
}

/// Starts Winsock 2.2.
/// @return True if it started.
static bool wsa_init() {
    WSADATA d;
    return WSAStartup(MAKEWORD(2, 2), &d) == 0;
}

/// The longest command line the server reads: far above any command (`result`'s text is the longest), and small
/// enough that a peer sending without line breaks can't fill the memory (#201).
static const size_t MAX_LINE = 64 * 1024;
/// How long a new connection has to send its token: any program on the PC can connect, of any Windows user (#201).
static const DWORD TOKEN_WITHIN_MS = 3000;

/// Reads one '\\n'-terminated line.
/// @param s The socket.
/// @param out Gets the line, without the line break.
/// @param max Gives up once the line is this long.
/// @return False when the peer closed before a full line, the read timed out or the line got too long.
static bool read_line(SOCKET s, std::string& out, size_t max = std::string::npos) {
    out.clear();
    char c;
    while (out.size() < max && recv(s, &c, 1, 0) == 1) {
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

/// Closes a connection whose last reply is sent, so the reply arrives. On Windows, closing a socket with unread data
/// in it (the client's command line after a refused token) resets the connection, and the reset can throw the reply
/// away before the client reads it (issue #52): so say we're done sending, drop what's left, then close.
/// @param s The socket; closed on return.
static void close_after_reply(SOCKET s) {
    shutdown(s, SD_SEND);
    DWORD wait = 1000;  // a client that never closes its side doesn't keep the thread
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&wait, sizeof wait);
    char drop[256];
    while (recv(s, drop, sizeof drop, 0) > 0) {}
    closesocket(s);
}

std::string ipc_one_line(std::string reply) {
    for (size_t i = 0; (i = reply.find_first_of("\r\n", i)) != std::string::npos; i += 2)
        reply.replace(i, 1, reply[i] == '\n' ? "\\n" : "\\r");
    return reply;
}

bool ipc_serve(HWND ui, const rty::logging::Logger& parent,
               std::function<void(uintptr_t socket, const std::string& command)> results) {
    if (!wsa_init()) return false;
    SOCKET ls = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in a = loopback();
    if (ls == INVALID_SOCKET || bind(ls, (sockaddr*)&a, sizeof a) != 0 || listen(ls, SOMAXCONN) != 0) {
        closesocket(ls);
        return false;
    }
    rty::logging::Logger log("Ipc", parent);
    std::string token = new_token();  // only now: we're the running instance
    std::thread([ls, ui, log, token, results] {
        for (;;) {
            SOCKET c = accept(ls, nullptr, nullptr);
            if (c == INVALID_SOCKET) continue;
            std::thread([c, ui, log, token, results] {
                IpcCommand cmd;
                DWORD wait = TOKEN_WITHIN_MS;
                setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, (const char*)&wait, sizeof wait);
                bool known = read_line(c, cmd.line, MAX_LINE) && cmd.line == "token " + token;
                if (!known && cmd.line.size() >= MAX_LINE) {  // not drained: it would read the rest of the flood
                    LOG_WARN(log, "a connection that sent no line break was closed");
                    closesocket(c);
                    return;
                }
                if (!known) {
                    LOG_WARN(log, "a connection without the right token was refused");
                    send_all(c, "err bad token\n");
                    close_after_reply(c);
                    return;
                }
                wait = 0;  // known: a script may wait as long as it likes between commands
                setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, (const char*)&wait, sizeof wait);
                while (read_line(c, cmd.line, MAX_LINE)) {
                    if (results && cmd.line.rfind("results ", 0) == 0) {  // the connection becomes a result stream
                        results((uintptr_t)c, cmd.line);
                        break;
                    }
                    cmd.reply = "err app is closing";
                    SendMessageW(ui, WM_IPC_COMMAND, 0, (LPARAM)&cmd);  // runs on the UI thread, blocks until handled
                    LOG_DEBUG(log, "%s  ->  %s", cmd.line.c_str(), cmd.reply.c_str());
                    send_all(c, ipc_one_line(cmd.reply) + "\n");
                }
                closesocket(c);
            }).detach();
        }
    }).detach();
    return true;
}

bool ipc_send(const std::string& line, std::string& reply, int limit_ms) {
    if (!wsa_init()) return false;
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    // Nobody listens: say so at once. By default Windows tries for 2 s, which every start of an app test paid.
    TCP_INITIAL_RTO_PARAMETERS once{TCP_INITIAL_RTO_UNSPECIFIED_RTT, TCP_INITIAL_RTO_NO_SYN_RETRANSMISSIONS};
    DWORD n;
    WSAIoctl(s, SIO_TCP_INITIAL_RTO, &once, sizeof once, nullptr, 0, &n, nullptr, nullptr);
    sockaddr_in a = loopback();
    bool ok = s != INVALID_SOCKET && connect(s, (sockaddr*)&a, sizeof a) == 0;
    if (ok) {
        DWORD wait = (DWORD)limit_ms;  // 0: no limit
        setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&wait, sizeof wait);
        send_all(s, "token " + read_token() + "\n" + line + "\n");
        WSASetLastError(0);        // a closed connection sets none: not an earlier call's
        if (!read_line(s, reply))  // running, though
            reply = WSAGetLastError() == WSAETIMEDOUT
                        ? "err no reply to `" + line + "` within " + std::to_string(limit_ms) + " ms"
                        : "err the app closed the connection without a reply";
    }
    closesocket(s);
    return ok;
}

uintptr_t ipc_open(const std::string& line) {
    if (!wsa_init()) return ~(uintptr_t)0;
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in a = loopback();
    if (s == INVALID_SOCKET || connect(s, (sockaddr*)&a, sizeof a) != 0) {
        closesocket(s);
        return ~(uintptr_t)0;
    }
    send_all(s, "token " + read_token() + "\n" + line + "\n");
    return (uintptr_t)s;
}

void ipc_write(uintptr_t socket, const std::string& line) { send_all((SOCKET)socket, line + "\n"); }

bool ipc_read(uintptr_t socket, std::string& line, int timeout_ms) {
    DWORD wait = (DWORD)timeout_ms;
    setsockopt((SOCKET)socket, SOL_SOCKET, SO_RCVTIMEO, (const char*)&wait, sizeof wait);
    return read_line((SOCKET)socket, line);
}

void ipc_close(uintptr_t socket) { closesocket((SOCKET)socket); }
