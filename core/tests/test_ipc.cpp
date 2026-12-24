// Unit test for the IPC server and client (issue #52): a connection with a wrong token gets "err bad token" every
// time, not a reset that the client took for "no running instance". The server runs in this test, on the app's port,
// with a token file in a temporary folder; no app, no window. Ignored while an R-TP0 holds the port.
#include <winsock2.h>
#include <filesystem>
#include <fstream>
#include <string>
#include "rty/app/ipc.h"
#include "rty/core/logging.h"
#include "rty_test.h"

static std::filesystem::path g_token;  // the token file ipc_serve wrote
static bool g_serving = false;

static void serve() {
    if (g_serving) return;
    // The token goes to %LOCALAPPDATA%\R-TP0: a temporary one, never the user's.
    std::filesystem::path local = std::filesystem::temp_directory_path() / "rty-test-ipc";
    std::filesystem::create_directories(local);
    _wputenv_s(L"LOCALAPPDATA", local.wstring().c_str());
    g_token = local / "R-TP0" / "ipc-token";
    static rty::logging::Logger log("Test");
    if (!ipc_serve(nullptr, log)) TEST_IGNORE_MESSAGE("the IPC port is taken (an R-TP0 is running?)");
    g_serving = true;
}

static std::string read_token() {
    std::ifstream f(g_token);
    std::string token;
    std::getline(f, token);
    return token;
}

static void write_token(const std::string& token) { std::ofstream(g_token, std::ios::trunc) << token; }

static void test_right_token_reaches_the_app() {
    serve();
    std::string reply;
    TEST_ASSERT_TRUE(ipc_send("ping", reply));
    ASSERT_STR("err app is closing", reply);  // no UI window here: the command isn't handled
}

static void test_wrong_token_always_gets_its_reply() {
    serve();
    std::string right = read_token();
    write_token("not-the-token");
    for (int i = 0; i < 200; ++i) {  // it used to lose the reply about 1 in 4 times
        std::string reply;
        bool sent = ipc_send("ping", reply);
        TEST_ASSERT_TRUE_MESSAGE(sent, "a refused connection counted as no running instance");
        ASSERT_STR("err bad token", reply);
    }
    write_token(right);
}

// A raw connection to the server, sending what it's given.
static SOCKET raw(const std::string& data) {
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(ipc_port());
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    TEST_ASSERT_EQUAL(0, connect(s, (sockaddr*)&a, sizeof a));
    if (!data.empty()) send(s, data.data(), (int)data.size(), 0);
    return s;
}

// Whether the server closed s within ms (it read nothing more from it).
static bool closed_within(SOCKET s, int ms) {
    DWORD wait = (DWORD)ms;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&wait, sizeof wait);
    char buf[256];
    int n;
    while ((n = recv(s, buf, sizeof buf, 0)) > 0) {}
    return n == 0 || WSAGetLastError() != WSAETIMEDOUT;
}

// #201: a peer that sends megabytes without a line break is closed, before the token; the server goes on.
static void test_endless_line_closed() {
    serve();
    SOCKET s = raw("");
    std::string chunk(64 * 1024, 'A');
    for (int i = 0; i < 64; ++i) {  // 4 MB: well past the limit; send fails once the server closed
        if (send(s, chunk.data(), (int)chunk.size(), 0) <= 0) break;
    }
    TEST_ASSERT_TRUE(closed_within(s, 2000));
    closesocket(s);
    std::string reply;
    TEST_ASSERT_TRUE(ipc_send("ping", reply));
    ASSERT_STR("err app is closing", reply);
}

// #201: a connection that never sends its token is closed after a few seconds, so it doesn't keep a thread.
static void test_silent_connection_closed() {
    serve();
    SOCKET s = raw("");
    ULONGLONG t = GetTickCount64();
    TEST_ASSERT_TRUE_MESSAGE(closed_within(s, 6000), "still open after 6 s");
    TEST_ASSERT_LESS_THAN(6000, (int)(GetTickCount64() - t));
    closesocket(s);
}

// #239: a reply goes out as one line; its breaks as \n and \r, as `text` takes them.
static void test_reply_is_one_line() {
    ASSERT_STR("ok text=a\\nb\\r\\nc", ipc_one_line("ok text=a\nb\r\nc"));
    ASSERT_STR("ok pong", ipc_one_line("ok pong"));
    ASSERT_STR("\\n\\n", ipc_one_line("\n\n"));
}

// Nobody listens: known at once, not after Windows' 2 s of trying again.
static void test_closed_port_is_known_at_once() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    SOCKET held = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);  // bound and never listening: nobody else can answer there
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    int len = sizeof a;
    TEST_ASSERT_EQUAL(0, bind(held, (sockaddr*)&a, sizeof a));
    getsockname(held, (sockaddr*)&a, &len);
    unsigned short port = ipc_port();
    ipc_set_port(ntohs(a.sin_port));
    std::string reply;
    ULONGLONG t = GetTickCount64();
    bool sent = ipc_send("ping", reply);
    int ms = (int)(GetTickCount64() - t);
    ipc_set_port(port);
    closesocket(held);
    TEST_ASSERT_FALSE(sent);
    TEST_ASSERT_LESS_THAN(1000, ms);
}

RTY_TESTS(RUN_TEST(test_right_token_reaches_the_app); RUN_TEST(test_wrong_token_always_gets_its_reply);
          RUN_TEST(test_closed_port_is_known_at_once); RUN_TEST(test_reply_is_one_line);
          RUN_TEST(test_endless_line_closed); RUN_TEST(test_silent_connection_closed);)
