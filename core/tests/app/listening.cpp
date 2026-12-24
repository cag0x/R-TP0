// Listening: the devices, a lost one, and stopping in the middle of a clip.
#include "app_test.h"
#include "rty/core/audio_file.h"
#include "talk.h"

using app_test::send;
using app_test::start_app;
using app_test::tmp;

RTY_APP_TEST(test_capture_loopback) {
    start_app("capture");
    EXPECT("ok recording", "capture start");  // the default output, silent or not
    Sleep(1000);
    std::string got = send("capture take echo-engine");
    TEST_ASSERT_TRUE_MESSAGE(std::regex_search(got, std::regex(R"(seconds=(0\.[89]|1\.\d).*text=echo 1\d{4} samples)")),
                             got.c_str());
    TEST_ASSERT_FALSE_MESSAGE(app_test::log_has("text=echo"), "run.log keeps what was heard at info");
    EXPECT("ok stopped", "capture stop");
    EXPECT("ok recording", "capture start");
    Sleep(1000);
    EXPECT("ok seconds=1", "capture save " + tmp("app-capture.wav"));
    EXPECT("ok stopped", "capture stop");
    EXPECT("err usage: capture", "capture sideways");
}

// "Find speech by" offers the voice model only when its plugin is loaded (#173): the test plugins don't have it, so
// loudness is the only choice and the default, and no row is greyed out or hidden for it. With the plugin (it needs a
// graphics driver, which CI lacks) it is "voice" by default, the rows only loudness uses greyed out and the loudness
// group hidden: checked by hand, see #280 and its UI audit pull request.
RTY_APP_TEST(test_find_speech_by) {
    start_app("find-speech");
    EXPECT("ok find=loudness", "plugin-setting listening find");
    EXPECT("err find must be one of: loudness", "plugin-setting listening find voice");
    EXPECT("ok advanced=on", "advanced listening on");
    std::string rows = send("page listening");
    TEST_ASSERT_TRUE_MESSAGE(rows.find("| Ignore sound quieter than: edit text |") != std::string::npos, rows.c_str());
    TEST_ASSERT_TRUE_MESSAGE(rows.find("| Voice filter: toggle |") != std::string::npos, rows.c_str());
    TEST_ASSERT_TRUE_MESSAGE(rows.find("| Clips › Step length: number text |") != std::string::npos, rows.c_str());
    TEST_ASSERT_TRUE_MESSAGE(rows.find("| Loudness (CFAR) › Steps left out: number") != std::string::npos,
                             rows.c_str());
    TEST_ASSERT_TRUE_MESSAGE(rows.find("(greyed)") == std::string::npos, rows.c_str());
}

RTY_APP_TEST(test_devices_by_driver) {
    start_app("drivers");
    std::string got = send("devices");
    TEST_ASSERT_TRUE_MESSAGE(got.find(" | WASAPI: Output: ") != std::string::npos, got.c_str());
    // Grouped: every WASAPI source, then DirectSound, then MME, each driver's microphone opened through it.
    const char* drivers[] = {"WASAPI", "DirectSound", "MME"};
    bool recorded[3] = {};
    size_t last_group = 0;
    std::regex source(R"( \| (\w+): (Output|Microphone): ([^|]*[^ |]))");
    std::smatch m;
    for (auto it = got.cbegin(); std::regex_search(it, got.cend(), m, source); it = m[0].second) {
        size_t group = std::find(drivers, drivers + 3, m[1].str()) - drivers;
        TEST_ASSERT_TRUE_MESSAGE(group < 3 && group >= last_group, got.c_str());
        last_group = group;
        if (m[2] != "Microphone" || recorded[group]) continue;
        recorded[group] = true;  // the first microphone of each driver records through it
        EXPECT("ok recording", "capture start " + m[1].str() + ": Microphone: " + m[3].str());
        Sleep(1500);
        EXPECT("ok seconds=1", "capture save " + tmp("app-capture-" + m[1].str() + ".wav"));
    }
    EXPECT("ok stopped", "capture stop");
    EXPECT("err no source MME: Microphone: nothing", "capture start MME: Microphone: nothing");
}

RTY_APP_TEST(test_listening_and_lost_device) {
    start_app("listen");
    EXPECT("ok |", "devices");
    EXPECT("ok source=Default output", "plugin-setting input source");
    EXPECT("ok engine=echo-engine", "plugin-setting input engine");
    EXPECT("ok listen=false", "plugin-setting input listen");
    if (send("plugin-setting input model").find(".bin") != std::string::npos) {  // a model file to listen with
        EXPECT("ok listen=true", "plugin-setting input listen true");
        Sleep(500);
        EXPECT("ok running=1", "live state");
        EXPECT("ok", "live heard");
        EXPECT("ok listen=false", "plugin-setting input listen false");
        Sleep(500);
        EXPECT("ok running=0", "live state");
    }
    // A device that goes away (unplugged, disabled): listening waits and carries on by itself when it's back.
    EXPECT("ok running=1 waiting=0", "live start echo-engine");
    EXPECT("ok running=1", "live lose");
    Sleep(1500);
    EXPECT("ok running=1 waiting=0", "live state");
    EXPECT_HAS(" wait_p99=", "live state");  // how long audio waits for the detector
    EXPECT_LOG("the default output is gone: waiting for it");
    EXPECT_LOG("the default output is back: listening again");
    EXPECT("ok linger_ms=0", "set linger_ms 0");  // words stay, but not those that would never settle
    EXPECT("ok", "result final Settled.");
    EXPECT("ok", "result partial not settled");
    EXPECT_HAS("not settled", "state");
    EXPECT("ok running=0", "live stop");
    EXPECT_HAS("Settled.", "state");
    TEST_ASSERT_TRUE(send("state").find("not settled") == std::string::npos);
}

// Windows' audio service takes a minute for each device list (#178): the app starts, answers and quits meanwhile.
// A program's first start on a PC can take 25 s by itself.
RTY_APP_TEST(test_slow_audio_service) {
    ULONGLONG t = GetTickCount64();
    auto since = [&t] { return (int)(GetTickCount64() - t); };
    start_app("slow-devices", false, L"test-plugins", L"--slow-devices 60000");
    int started = since();
    int slowest = 0;
    for (int i = 0; i < 25; ++i, Sleep(100)) {
        t = GetTickCount64();
        EXPECT("ok pong", "ping");
        slowest = std::max(slowest, since());
    }
    printf("started in %d ms, slowest answer %d ms\n", started, slowest);
    TEST_ASSERT_LESS_THAN_MESSAGE(40000, started, "starting waits for the device list");
    TEST_ASSERT_LESS_THAN_MESSAGE(1000, slowest, "the app stands still while the devices are listed");
    EXPECT("ok", "quit");
    TEST_ASSERT_EQUAL_MESSAGE(0, app_test::wait_exit(3000), "quitting waits for the device list");
}

// Windows' audio service takes a minute to open a device (#178): listening turns on and off at once, live state says
// that it waits (the subtitle's "Waiting for" follows it), and quitting doesn't wait either.
RTY_APP_TEST(test_slow_device_opening) {
    auto quick = [](const std::string& command) {
        ULONGLONG t = GetTickCount64();
        std::string reply = send(command);
        TEST_ASSERT_LESS_THAN_MESSAGE(1000, (int)(GetTickCount64() - t), command.c_str());
        return reply;
    };
    start_app("slow-open", false, L"test-plugins", L"--debug --slow-devices 60000");
    ASSERT_STR("ok running=1 waiting=0", quick("live start echo-engine").substr(0, 22).c_str());
    for (int i = 0; i < 40 && send("live state").find("waiting=1") == std::string::npos; ++i) Sleep(100);
    EXPECT_HAS("waiting=1", "live state");  // after a second
    EXPECT_LOG("opening the default output takes long: waiting for it");
    ASSERT_STR("ok pong", quick("ping").c_str());
    ASSERT_STR("ok running=0", quick("live stop").substr(0, 12).c_str());
    ASSERT_STR("ok running=1", quick("live start echo-engine").substr(0, 12).c_str());
    EXPECT("ok", "quit");
    TEST_ASSERT_EQUAL_MESSAGE(0, app_test::wait_exit(5000), "quitting waits for the device");
    EXPECT_LOG("exiting without waiting for Windows' audio service");
}

// The engine is in the middle of a long clip: the app still answers at once, the clip's text never shows, and
// listening again, loading a model and quitting don't hang on it.
// A new run starts a new stream (#226): scripts and outputs get clear+restart, after the stopped run's late text.
RTY_APP_TEST(test_restart_after_late_text) {
    std::string wav = tmp("app-restart.wav"), why, line;
    SetEnvironmentVariableA("RTY_ECHO_DELAY_MS", "1500");
    start_app("restart");
    SetEnvironmentVariableA("RTY_ECHO_DELAY_MS", nullptr);
    TEST_ASSERT_TRUE_MESSAGE(rty::audio::write_wav(rty::widen(wav), talk(), why), why.c_str());
    uintptr_t listener = ipc_open("results listen");
    TEST_ASSERT_TRUE(ipc_read(listener, line, 2000));
    auto next_restart = [&](bool* late) {  // reads until clear+restart; late: whether late text came first
        for (ULONGLONG end = GetTickCount64() + 8000; GetTickCount64() < end;) {
            if (!ipc_read(listener, line, 1000)) continue;
            if (late && line.find(R"("late")") != std::string::npos) *late = true;
            if (line.find(R"("flags":["clear","restart"])") != std::string::npos) return true;
        }
        return false;
    };
    EXPECT("ok running=1", "live start echo-engine");
    TEST_ASSERT_TRUE_MESSAGE(next_restart(nullptr), "a new run starts a new stream");
    EXPECT("ok running=1", "live feed " + wav);
    for (int i = 0; i < 50 && send("live state").find("clips=1") == std::string::npos; ++i) Sleep(100);
    EXPECT_HAS("clips=1", "live state");
    EXPECT("ok running=0", "live stop");
    EXPECT("ok running=1", "live start echo-engine");
    bool late = false;
    TEST_ASSERT_TRUE_MESSAGE(next_restart(&late), "the next run starts a new stream too");
    TEST_ASSERT_TRUE_MESSAGE(late, "the stopped run's late text comes before it");
    ipc_close(listener);
}

RTY_APP_TEST(test_stop_while_transcribing) {
    auto quick = [](const std::string& command) {
        ULONGLONG t = GetTickCount64();
        std::string reply = send(command);
        TEST_ASSERT_LESS_THAN_MESSAGE(2000, (int)(GetTickCount64() - t), command.c_str());
        return reply;
    };
    std::string wav = tmp("app-talk.wav"), why;
    auto feed = [&] {
        EXPECT("ok running=1", "live feed " + wav);
        for (int i = 0; i < 50 && send("live state").find("clips=1") == std::string::npos; ++i) Sleep(100);
        EXPECT_HAS("clips=1 results=0", "live state");
    };
    SetEnvironmentVariableA("RTY_ECHO_DELAY_MS", "6000");
    start_app("stop-busy");  // makes the tmp folder
    TEST_ASSERT_TRUE_MESSAGE(rty::audio::write_wav(rty::widen(wav), talk(), why), why.c_str());
    SetEnvironmentVariableA("RTY_ECHO_DELAY_MS", nullptr);
    EXPECT("ok running=1", "live start echo-engine");
    feed();
    ASSERT_STR("ok running=0", quick("live stop").substr(0, 12).c_str());
    EXPECT_LOG("stopped; what was said before is still written down");
    ASSERT_STR("ok running=1", quick("live start echo-engine").substr(0, 12).c_str());
    Sleep(7000);  // past the first clip's end
    EXPECT_HAS("results=0", "live state");
    // Its text is late (#175): for the records, not the screen
    TEST_ASSERT_TRUE_MESSAGE(send("state").find("echo") == std::string::npos, "the stopped clip's text is shown");
    feed();
    EXPECT("ok", "quit");
    // The clip's text is for the records (#175): quitting waits for it 5 s at most, the engine takes 6
    TEST_ASSERT_EQUAL_MESSAGE(0, app_test::wait_exit(9000), "quitting waits for the engine");
    EXPECT_LOG("quitting without the text of what was said last");
}
