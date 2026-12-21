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
          RUN_TEST(test_closed_port_is_known_at_once);)
