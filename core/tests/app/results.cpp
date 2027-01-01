// Results on their way to the outputs and to scripts over IPC.
#include "app_test.h"

using app_test::send;
using app_test::start_app;
using app_test::tmp;

// The subtitle's text once it contains part, polled (results from a proxy arrive later); "" if it never does.
static std::string subtitle_has(const std::string& part) {
    std::string state;
    for (int i = 0; i < 40; ++i, Sleep(50))
        if ((state = send("state")).find(part) != std::string::npos) return state;
    return "";
}

// #240: a proxy that disconnects while no result flows frees its place: a new one connects.
RTY_APP_TEST(test_proxy_comes_back) {
    start_app("results-proxy-back");
    std::string line;
    uintptr_t proxy = ipc_open("results proxy");
    TEST_ASSERT_TRUE(ipc_read(proxy, line, 2000));
    ASSERT_STR("ok", line);
    ipc_close(proxy);  // no result flows meanwhile
    Sleep(1000);
    uintptr_t again = ipc_open("results proxy");
    TEST_ASSERT_TRUE(ipc_read(again, line, 2000));
    ipc_close(again);
    ASSERT_STR("ok", line);
}

RTY_APP_TEST(test_results_over_ipc) {
    start_app("results");
    std::string line;
    uintptr_t listener = ipc_open("results listen");
    TEST_ASSERT_TRUE(ipc_read(listener, line, 2000));
    ASSERT_STR("ok", line);
    EXPECT("ok", "result final plain");  // no proxy: straight to the outputs and the listener
    TEST_ASSERT_TRUE(ipc_read(listener, line, 2000));
    TEST_ASSERT_TRUE_MESSAGE(line.find(R"("flags":["final"])") != std::string::npos, line.c_str());
    TEST_ASSERT_TRUE_MESSAGE(line.find(R"("text":"plain")") != std::string::npos, line.c_str());

    uintptr_t proxy = ipc_open("results proxy 1500");
    TEST_ASSERT_TRUE(ipc_read(proxy, line, 2000));
    ASSERT_STR("ok", line);
    uintptr_t second = ipc_open("results proxy");
    TEST_ASSERT_TRUE(ipc_read(second, line, 2000));
    ASSERT_STR("err a proxy is already connected", line);
    ipc_close(second);

    EXPECT("ok", "result clear+final original");  // the proxy changes it
    TEST_ASSERT_TRUE(ipc_read(proxy, line, 2000));
    TEST_ASSERT_TRUE_MESSAGE(line.find(R"("id":1)") != std::string::npos, line.c_str());
    TEST_ASSERT_TRUE(send("state").find("text=original") == std::string::npos);  // held: no output has it yet
    ipc_write(proxy, R"({"id":1,"text":"changed"})");
    TEST_ASSERT_FALSE(subtitle_has("text=changed").empty());
    TEST_ASSERT_TRUE(ipc_read(listener, line, 2000));
    TEST_ASSERT_TRUE_MESSAGE(line.find(R"("text":"changed")") != std::string::npos, line.c_str());

    EXPECT("ok", "result clear+final dropped");  // the proxy drops it
    TEST_ASSERT_TRUE(ipc_read(proxy, line, 2000));
    ipc_write(proxy, R"({"id":2,"drop":true})");
    EXPECT("ok", "result clear+final next");  // unanswered: passed on as it was after 1.5 s
    TEST_ASSERT_TRUE(ipc_read(proxy, line, 2000));
    TEST_ASSERT_TRUE(ipc_read(listener, line, 4000));
    TEST_ASSERT_TRUE_MESSAGE(line.find(R"("text":"next")") != std::string::npos, line.c_str());  // not "dropped"

    ipc_close(proxy);  // gone: results go straight on again
    Sleep(300);
    EXPECT("ok", "result clear+final direct");
    EXPECT_HAS("text=direct", "state");
    ipc_close(listener);
}

// How unsure provisional words are reaches scripts, and a proxy can keep or change it (issue #16).
RTY_APP_TEST(test_unsure_over_ipc) {
    start_app("unsure");
    std::string line;
    uintptr_t listener = ipc_open("results listen"), proxy = ipc_open("results proxy 5000");
    TEST_ASSERT_TRUE(ipc_read(listener, line, 2000));
    TEST_ASSERT_TRUE(ipc_read(proxy, line, 2000));
    auto through = [&](const std::string& command, const std::string& answer, const char* want) {
        EXPECT("ok", command);
        TEST_ASSERT_TRUE(ipc_read(proxy, line, 2000));
        ipc_write(proxy, answer);
        TEST_ASSERT_TRUE(ipc_read(listener, line, 4000));
        TEST_ASSERT_TRUE_MESSAGE(line.find(want) != std::string::npos, line.c_str());
    };
    through("result partial one", R"({"id":1})", R"("unsure":0)");
    through("result partial two", R"({"id":2,"unsure":200})", R"("unsure":200)");
    through("result partial three", R"({"id":3,"unsure":200,"flags":["final"]})", R"("flags":["final"])");
    TEST_ASSERT_TRUE_MESSAGE(line.find("unsure") == std::string::npos, line.c_str());  // settled words are sure
    // Late text (#175) keeps its flag through a proxy, so the subtitle still leaves it out
    through("result final+late four", R"({"id":4,"flags":["final","late"]})", R"("flags":["final","late"])");
    TEST_ASSERT_TRUE_MESSAGE(send("state").find("four") == std::string::npos, "late text is shown");
    ipc_close(proxy);
    ipc_close(listener);
}

RTY_APP_TEST(test_outputs_get_results) {
    start_app("outputs");
    EXPECT("ok on-screen built-in running | echo-output 1.0 off", "outputs");  // the subtitle on, plugins off
    EXPECT("ok", "result final hello from the app");
    EXPECT_HAS("text=hello from the app", "state");
    EXPECT("ok echo-output running", "output echo-output on");
    EXPECT("ok", "result final hello from the app");
    EXPECT("ok", "result partial and more");
    EXPECT_HAS("text=hello from the app hello from the app and more", "state");  // partial follows final
    EXPECT("ok", "result clear+final+paragraph fresh");
    EXPECT_HAS("text=fresh", "state");
    EXPECT("err usage: result", "result loud nope");
    EXPECT_LOG(
        R"(\[Sender\]\[echo-output\]\[Plugins\]\[App\] echo_output\.cpp:\d+  echo: got "hello from the app" flags=2)");
    EXPECT("ok on-screen off", "output on-screen off");
    EXPECT("ok visible=0", "state");
    EXPECT("ok on-screen running", "output on-screen on");
    EXPECT("ok visible=1", "state");
    EXPECT("err no output named nope", "output nope on");
    EXPECT("err usage: output <name> on|off", "output on-screen maybe");
    EXPECT("ok page=where subtitles go", "settings-page where subtitles go");
    EXPECT_HAS("ok Subtitles on screen: toggle link | ", "page outputs");  // plain names, not "on-screen"
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok", "theme dark");
    EXPECT("ok", "screenshot settings " + tmp("app-outputs-dark.png"));
}

// #87: the translation stage between the glue and the outputs, with the echo translator.
RTY_APP_TEST(test_translation_stage) {
    start_app("results-translation");
    EXPECT("ok state=off target= translated=0 failed=0 last_ms=0 why=", "translation");
    EXPECT_HAS("err usage: translation", "translation no-such-plugin de");
    std::string line;
    uintptr_t listener = ipc_open("results listen");
    TEST_ASSERT_TRUE(ipc_read(listener, line, 2000));
    EXPECT_HAS("ok state=", "translation echo-translator de");
    EXPECT("ok", "result partial hel");  // provisional words go on as they are
    EXPECT("ok", "result final hello");
    TEST_ASSERT_TRUE(ipc_read(listener, line, 2000));
    TEST_ASSERT_TRUE_MESSAGE(line.find(R"("text":"hel")") != std::string::npos, line.c_str());
    TEST_ASSERT_TRUE_MESSAGE(line.find("original") == std::string::npos, line.c_str());
    TEST_ASSERT_TRUE(ipc_read(listener, line, 2000));
    TEST_ASSERT_TRUE_MESSAGE(line.find(R"("text":"[de] hello")") != std::string::npos, line.c_str());
    TEST_ASSERT_TRUE_MESSAGE(line.find(R"("original":"hello")") != std::string::npos, line.c_str());
    TEST_ASSERT_FALSE(subtitle_has("text=[de] hello").empty());
    EXPECT("ok", "result final again");  // the one before is its context
    TEST_ASSERT_TRUE(ipc_read(listener, line, 2000));
    TEST_ASSERT_TRUE_MESSAGE(line.find(R"x("text":"[de] again (1 before)")x") != std::string::npos, line.c_str());
    EXPECT_HAS("ok state=ready target=de translated=2 failed=0", "translation");
    EXPECT("ok state=off target= translated=0 failed=0 last_ms=0 why=", "translation off");
    EXPECT("ok", "result final plain");  // off: straight on
    TEST_ASSERT_TRUE(ipc_read(listener, line, 2000));
    TEST_ASSERT_TRUE_MESSAGE(line.find(R"("text":"plain")") != std::string::npos, line.c_str());
    ipc_close(listener);
}
