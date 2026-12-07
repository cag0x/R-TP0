#include "app/ipc.h"
#include <winsock2.h>
#include <thread>

static sockaddr_in loopback() {
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(IPC_PORT);
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    return a;
}

static bool wsa_init() {
    WSADATA d;
    return WSAStartup(MAKEWORD(2, 2), &d) == 0;
}

// Reads one '\n'-terminated line. Returns false when the peer closed before a full line.
static bool read_line(SOCKET s, std::string& out) {
    out.clear();
    char c;
    while (recv(s, &c, 1, 0) == 1) {
        if (c == '\n') return true;
        if (c != '\r') out += c;
    }
    return false;
}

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
    std::thread([ls, ui, log] {
        for (;;) {
            SOCKET c = accept(ls, nullptr, nullptr);
            if (c == INVALID_SOCKET) continue;
            IpcCommand cmd;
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
        send_all(s, line + "\n");
        ok = read_line(s, reply);
    }
    closesocket(s);
    return ok;
}
