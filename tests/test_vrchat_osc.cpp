// The VRChat chatbox plugin in the real app: results in over IPC, OSC packets out to a local UDP port (as VRChat's).
#include <winsock2.h>
#include <chrono>
#include "../plugins/vrchat-osc/chatbox.h"
#include "app_test.h"

static SOCKET g_socket = INVALID_SOCKET;

// Listens on a free local port and points the plugin there.
static void listen_and_point_plugin() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    g_socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    TEST_ASSERT_EQUAL(0, bind(g_socket, (sockaddr*)&addr, sizeof addr));
    int len = sizeof addr;
    getsockname(g_socket, (sockaddr*)&addr, &len);
    std::string port = std::to_string(ntohs(addr.sin_port));
    EXPECT("ok port=" + port, "plugin-setting vrchat-osc port " + port);
}

// The text of the next chatbox packet within ms, "" if none came.
static std::string next_text(int ms) {
    setsockopt(g_socket, SOL_SOCKET, SO_RCVTIMEO, (const char*)&ms, sizeof ms);
    char buf[2048];
    int n = recv(g_socket, buf, sizeof buf, 0);
    if (n <= 0) return "";
    std::string packet(buf, n), head = rty::vrchat::chatbox_packet("", true, false).substr(0, 24);
    TEST_ASSERT_TRUE_MESSAGE(packet.compare(0, 24, head) == 0, "not a /chatbox/input ,sTF packet");
    return packet.substr(24, packet.find('\0', 24) - 24);
}

static int64_t ms_since(std::chrono::steady_clock::time_point t) {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t).count();
}

static void test_chatbox_mirrors_the_subtitle() {
    app_test::start_app("vrchat-osc", false, L"plugins");
    listen_and_point_plugin();
    EXPECT("ok linger_ms=2000", "set linger_ms 2000");  // the plugin follows the subtitle's settings
    EXPECT("ok vrchat-osc running", "output vrchat-osc on");

    auto t = std::chrono::steady_clock::now();
    EXPECT("ok", "result final Hello there.");
    ASSERT_STR("Hello there.", next_text(1000));  // at once
    TEST_ASSERT_LESS_THAN(500, ms_since(t));
    EXPECT("ok", "result final How are you?");
    ASSERT_STR("Hello there.\nHow are you?", next_text(3000));
    TEST_ASSERT_GREATER_OR_EQUAL(1400, ms_since(t));  // not before the 1500 ms interval
    t = std::chrono::steady_clock::now();
    ASSERT_STR("How are you?", next_text(3000));      // the oldest sentence lingered out, as on screen
    TEST_ASSERT_GREATER_OR_EQUAL(1400, ms_since(t));  // again not before the interval
    ASSERT_STR("", next_text(6000));                  // the last one went too: no empty box, and then the box is gone
    EXPECT("ok", "result final New.");
    ASSERT_STR("New.", next_text(1000));  // started over: nothing from before
}

RTY_APP_TESTS(RUN_TEST(test_chatbox_mirrors_the_subtitle);)
