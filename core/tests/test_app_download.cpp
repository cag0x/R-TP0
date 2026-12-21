// Model downloads in the real app (issue #55): the echo engine's catalog model echo-tiny is served by http_server.h on
// 127.0.0.1 (--catalog-url) into build\tmp\app-<name>\models (--models-dir), so no internet and nothing in the user's
// folders. 16 MiB over 8 connections of 256 KiB/s each: about 8 s for the whole file.
#include <chrono>
#include <functional>
#include "app_test.h"
#include "http_server.h"

using app_test::send;

static const uint64_t FILE_SIZE = 16 << 20;                                  // as echo-tiny says in its catalog
static const char* const MODEL = "echo-tiny (download 16 MB, MIT license)";  // its Model choice

// Starts the app with the test server as the catalog and its own models folder (fresh unless keep).
static void start_with(test_http::Server& server, const std::string& name, bool keep = false) {
    std::wstring models = app_test::build_dir() + L"\\tmp\\app-" + rty::widen(name) + L"-models";
    std::error_code ec;
    if (!keep) std::filesystem::remove_all(models, ec);
    app_test::start_app(
        name, keep, L"test-plugins",
        L"--catalog-url http://127.0.0.1:" + std::to_wstring(server.port) + L" --models-dir \"" + models + L"\"");
    EXPECT("ok engine=echo-engine", "plugin-setting input engine");
    EXPECT("ok model=echo-tiny", (std::string("plugin-setting input model ") + MODEL).c_str());
}

// Waits up to ms for ok(the reply to command); returns the last reply.
static std::string wait_for(const char* command, const std::function<bool(const std::string&)>& ok, int ms) {
    auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
    std::string got;
    while (!ok(got = send(command)) && std::chrono::steady_clock::now() < end) Sleep(50);
    return got;
}

// The percent in a `fetch` reply while downloading, else -1.
static int percent(const std::string& fetch) {
    size_t at = fetch.find(": ");
    return fetch.rfind("ok downloading ", 0) == 0 && at != std::string::npos ? std::atoi(fetch.c_str() + at + 2) : -1;
}

static bool done(const std::string& fetch) { return fetch == "ok done echo-tiny, verified (SHA-256)"; }
static bool at_30(const std::string& f) { return percent(f) >= 30; }

// The model file, when it's in.
static bool model_on_disk(const std::string& name) {
    return std::filesystem::exists(app_test::build_dir() + L"\\tmp\\app-" + rty::widen(name) +
                                   L"-models\\echo-tiny.bin");
}

// The bytes the app asks the server for from now until the download is done.
static uint64_t asked_until_done(test_http::Server& server, uint64_t before) {
    std::string got = wait_for("fetch", done, 20000);
    TEST_ASSERT_TRUE_MESSAGE(done(got), got.c_str());
    return server.asked - before;
}

// Turning Listening off at ~30% cancels the download; on again goes on there, only the rest is fetched, and listening
// starts.
RTY_APP_TEST(test_download_listen_off_and_on_again) {
    test_http::Server server(FILE_SIZE, 512 << 10);
    start_with(server, "download-again");
    EXPECT("ok listen=true", "plugin-setting input listen true");
    std::string got = wait_for("fetch", at_30, 10000);
    TEST_ASSERT_TRUE_MESSAGE(at_30(got), got.c_str());
    EXPECT("ok listen=false", "plugin-setting input listen false");
    got = wait_for("fetch", [](const std::string& f) { return f == "ok cancelled"; }, 2000);  // applied a moment later
    ASSERT_STR("ok cancelled", got);
    int gets = server.gets;
    Sleep(500);
    TEST_ASSERT_EQUAL_MESSAGE(gets, server.gets.load(), "still downloading");
    TEST_ASSERT_FALSE(model_on_disk("download-again"));
    uint64_t before = server.asked;
    EXPECT("ok listen=true", "plugin-setting input listen true");
    got = wait_for("fetch", [](const std::string& f) { return f.find("% of") != std::string::npos; }, 5000);
    TEST_ASSERT_TRUE_MESSAGE(at_30(got), got.c_str());  // its first progress
    TEST_ASSERT_LESS_OR_EQUAL_UINT64(FILE_SIZE * 70 / 100, asked_until_done(server, before));
    EXPECT_LOG("going on with the download of echo-tiny at [4-9] MB");
    got = wait_for("live state", [](const std::string& s) { return app_test::starts_with(s, "ok running=1"); }, 5000);
    TEST_ASSERT_TRUE_MESSAGE(app_test::starts_with(got, "ok running=1"), got.c_str());
}

// Quitting partway: the app ends at once, and the next run goes on with the download there.
RTY_APP_TEST(test_download_quit_then_again) {
    test_http::Server server(FILE_SIZE, 512 << 10);
    start_with(server, "download-quit");
    EXPECT("ok listen=true", "plugin-setting input listen true");
    std::string got = wait_for("fetch", at_30, 10000);
    TEST_ASSERT_TRUE_MESSAGE(at_30(got), got.c_str());
    auto quit = std::chrono::steady_clock::now();
    send("quit");
    TEST_ASSERT_EQUAL_MESSAGE(0, app_test::wait_exit(10000), "the app didn't end");
    TEST_ASSERT_TRUE_MESSAGE(std::chrono::steady_clock::now() - quit < std::chrono::seconds(3), "slow to quit");
    uint64_t before = server.asked;
    start_with(server, "download-quit", true);
    EXPECT("ok listen=true", "plugin-setting input listen true");
    TEST_ASSERT_LESS_OR_EQUAL_UINT64(FILE_SIZE * 70 / 100, asked_until_done(server, before));
}

// The file on the server changed after a cancel: the download starts over, and the pill and the log say so.
RTY_APP_TEST(test_download_changed_starts_over) {
    test_http::Server server(FILE_SIZE, 512 << 10);
    start_with(server, "download-changed");
    EXPECT("ok downloading echo-tiny", "fetch start echo-tiny");
    std::string got = wait_for("fetch", at_30, 10000);
    TEST_ASSERT_TRUE_MESSAGE(at_30(got), got.c_str());
    EXPECT("ok cancelled", "fetch cancel");
    server.version = 2;
    uint64_t before = server.asked;
    EXPECT("ok downloading echo-tiny", "fetch start echo-tiny");
    const char* text = "ok kind=info text=The download starts over: the file on the server has changed";
    got = wait_for("pill", [&](const std::string& p) { return app_test::starts_with(p, text); }, 5000);
    TEST_ASSERT_TRUE_MESSAGE(app_test::starts_with(got, text), got.c_str());
    TEST_ASSERT_EQUAL_UINT64(FILE_SIZE, asked_until_done(server, before));
    EXPECT_LOG("the download of echo-tiny starts over: the file on the server has changed");
}

// IPC: fetch start, a second start while it runs, cancel (twice), start again, done; then it's on disk. The download's
// lines (progress, already downloading, cancelled) are on the pill only: an output (echo-output, as a
// VRChat chatbox would) never gets them.
RTY_APP_TEST(test_download_ipc_cancel_twice_and_again) {
    test_http::Server server(FILE_SIZE, 256 << 10);
    start_with(server, "download-ipc");
    EXPECT("ok echo-output running", "output echo-output on");
    EXPECT("ok", "result final a line from an engine.");  // the control: this one does reach the outputs
    EXPECT("ok idle", "fetch state");
    EXPECT("err nothing is downloading", "fetch cancel");
    EXPECT("err no model to download named nope", "fetch start nope");
    EXPECT("ok downloading echo-tiny", "fetch start echo-tiny");
    EXPECT("err echo-tiny is already downloading", "fetch start echo-tiny");
    std::string got = wait_for("fetch", at_30, 10000);
    TEST_ASSERT_TRUE_MESSAGE(at_30(got), got.c_str());
    // "already downloading" shows over the progress for 4 s, then the progress is back: in words, no MB/s.
    got = wait_for("pill", [](const std::string& p) { return app_test::starts_with(p, "ok kind=progress"); }, 5000);
    TEST_ASSERT_TRUE_MESSAGE(app_test::starts_with(got, "ok kind=progress text=Downloading the speech model · "),
                             got.c_str());
    EXPECT("ok cancelled", "fetch cancel");
    EXPECT("err nothing is downloading", "fetch cancel");
    EXPECT("ok cancelled", "fetch state");
    server.rate = 64 << 20;  // the rest is in at once: "Download cancelled" must not outlast it (issue #163)
    EXPECT("ok downloading echo-tiny", "fetch start echo-tiny");
    got = wait_for("fetch", done, 20000);
    TEST_ASSERT_TRUE_MESSAGE(done(got), got.c_str());
    TEST_ASSERT_TRUE(model_on_disk("download-ipc"));
    EXPECT_LOG(R"(downloaded the model echo-tiny, verified \(SHA-256\))");
    EXPECT("ok listen=false", "plugin-setting input listen");  // only downloaded: listening wasn't asked for
    EXPECT("ok none", "pill");                                 // "verified (SHA-256)" is for the log only
    EXPECT_LOG(R"(echo: got "a line from an engine\.")");
    TEST_ASSERT_FALSE_MESSAGE(app_test::log_has(R"(echo: got "[^"]*(Download|download|already|cancelled))"),
                              "an output got a download line");
}

// Cancelled, then quit: the app ends at once; what was downloaded stays, but never as the model.
RTY_APP_TEST(test_download_cancel_then_quit) {
    test_http::Server server(FILE_SIZE, 512 << 10);
    start_with(server, "download-cancel-quit");
    EXPECT("ok downloading echo-tiny", "fetch start echo-tiny");
    wait_for("fetch", at_30, 10000);
    EXPECT("ok cancelled", "fetch cancel");
    send("quit");
    TEST_ASSERT_EQUAL_MESSAGE(0, app_test::wait_exit(3000), "the app didn't end");
    TEST_ASSERT_TRUE(
        std::filesystem::exists(app_test::build_dir() + L"\\tmp\\app-download-cancel-quit-models\\echo-tiny.bin.part"));
    TEST_ASSERT_FALSE(model_on_disk("download-cancel-quit"));
}

// A cancelled download goes once another model is in.
RTY_APP_TEST(test_download_unfinished_goes_after_another) {
    test_http::Server server(FILE_SIZE, 512 << 10);
    start_with(server, "download-other");
    const std::wstring part = app_test::build_dir() + L"\\tmp\\app-download-other-models\\echo-tiny.bin.part";
    EXPECT("ok downloading echo-tiny", "fetch start echo-tiny");
    std::string got = wait_for("fetch", at_30, 10000);
    TEST_ASSERT_TRUE_MESSAGE(at_30(got), got.c_str());
    EXPECT("ok cancelled", "fetch cancel");
    server.rate = 64 << 20;
    EXPECT("ok downloading echo-other", "fetch start echo-other");
    TEST_ASSERT_TRUE(std::filesystem::exists(part));  // not before the other one is in
    const char* in = "ok done echo-other, verified (SHA-256)";
    got = wait_for("fetch", [&](const std::string& f) { return f == in; }, 20000);
    ASSERT_STR(in, got);
    TEST_ASSERT_FALSE(std::filesystem::exists(part));
    TEST_ASSERT_FALSE(std::filesystem::exists(part + L".json"));
    EXPECT_LOG("removed the unfinished download of echo-tiny");
}

// One nobody went on with for two weeks goes at the app's start. (A newer one stays: test_download_quit_then_again.)
RTY_APP_TEST(test_download_unfinished_goes_after_two_weeks) {
    test_http::Server server(FILE_SIZE, 512 << 10);
    const std::wstring part = app_test::build_dir() + L"\\tmp\\app-download-old-models\\echo-tiny.bin.part";
    std::filesystem::remove_all(std::filesystem::path(part).parent_path());
    std::filesystem::create_directories(std::filesystem::path(part).parent_path());
    TEST_ASSERT_TRUE(app_test::write_file(part, "x"));
    std::filesystem::last_write_time(part, std::filesystem::file_time_type::clock::now() - std::chrono::hours(15 * 24));
    start_with(server, "download-old", true);
    TEST_ASSERT_FALSE(std::filesystem::exists(part));
}

// A download's Cancel says so on the pill, and its progress goes; the app stays.
RTY_APP_TEST(test_download_cancel_on_pill) {
    test_http::Server server(FILE_SIZE, 256 << 10);
    start_with(server, "download-cancel-pill");
    EXPECT("ok downloading echo-tiny", "fetch start echo-tiny");
    std::string got = wait_for("fetch", at_30, 10000);
    TEST_ASSERT_TRUE_MESSAGE(at_30(got), got.c_str());
    EXPECT("ok cancelled", "fetch cancel");
    EXPECT_HAS("ok kind=info text=Download cancelled", "pill");
    Sleep(4200);
    EXPECT("ok none", "pill");  // no progress comes back
    EXPECT("ok pong", "ping");
}

// A file with one byte changed is refused, and no model is loaded.
RTY_APP_TEST(test_download_damaged_refused) {
    test_http::Server server(FILE_SIZE, 4 << 20);
    server.corrupt = true;
    start_with(server, "download-damaged");
    EXPECT("ok listen=true", "plugin-setting input listen true");
    std::string got = wait_for("fetch", [](const std::string& f) { return app_test::starts_with(f, "err"); }, 20000);
    ASSERT_STR("err Couldn't download the model echo-tiny: the file is damaged (its SHA-256 doesn't match)", got);
    // A warning on the pill and a badge on the tray icon, never a box over a game.
    const char* warning =
        "Couldn't download the speech model: the file is damaged (its SHA-256 doesn't match). "
        "Press Start to try again.";
    EXPECT_HAS(std::string("ok kind=warning text=") + warning, "pill");
    EXPECT_HAS("tip=R-TP0: Couldn't download the speech model balloon=", "tray");
    TEST_ASSERT_FALSE(model_on_disk("download-damaged"));
    EXPECT("ok running=0", "live state");
}

// A model picked before its download is still the one picked at the next start, when it's a file and no longer offered.
RTY_APP_TEST(test_downloaded_model_stays_picked) {
    test_http::Server server(FILE_SIZE, 64 << 20);
    start_with(server, "download-kept");
    EXPECT("ok downloading echo-tiny", "fetch start echo-tiny");
    std::string got = wait_for("fetch", done, 20000);
    TEST_ASSERT_TRUE_MESSAGE(done(got), got.c_str());
    send("quit");
    TEST_ASSERT_EQUAL(0, app_test::wait_exit(5000));
    // Another file, which is the default when nothing is saved.
    std::wstring models = app_test::build_dir() + L"\\tmp\\app-download-kept-models";
    TEST_ASSERT_TRUE(app_test::write_file(models + L"\\a-small.bin", "x"));
    app_test::start_app("download-kept", true, L"test-plugins", L"--models-dir \"" + models + L"\"");
    EXPECT("ok model=echo-tiny.bin", "plugin-setting input model");
    TEST_ASSERT_FALSE(app_test::log_has("saved input\\.model"));
}

// `models`: the catalog with its sizes in bytes and whether each model is on disk, and the graphics card if any.
RTY_APP_TEST(test_models_ipc) {
    test_http::Server server(FILE_SIZE, 64 << 20);
    start_with(server, "models");
    const char* tiny = R"({"download_bytes":16777216,"engine":"echo-engine","license":"MIT","name":"echo-tiny",)"
                       R"("on_disk":)";
    std::string got = send("models");
    TEST_ASSERT_TRUE_MESSAGE(app_test::starts_with(got, "ok {\"gpu\":"), got.c_str());
    TEST_ASSERT_TRUE_MESSAGE(got.find(std::string(tiny) + R"(false,"vram_bytes":1})") != std::string::npos,
                             got.c_str());
    TEST_ASSERT_TRUE_MESSAGE(
        got.find(R"("gpu":null)") != std::string::npos || got.find(R"("total_bytes":)") != std::string::npos,
        got.c_str());
    EXPECT("ok downloading echo-tiny", "fetch start echo-tiny");
    got = wait_for("fetch", done, 20000);
    TEST_ASSERT_TRUE_MESSAGE(done(got), got.c_str());
    got = send("models");
    TEST_ASSERT_TRUE_MESSAGE(got.find(std::string(tiny) + R"(true,"vram_bytes":1})") != std::string::npos, got.c_str());
}
