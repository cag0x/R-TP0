// The whisper plugin in the app: whisper.cpp's JFK sample on the GPU and the CPU, the VRAM guard, the device choice.
// Needs models\ggml-small-q5_1.bin (ignored without it) and a Vulkan GPU.
#include <chrono>
#include "app_test.h"

using app_test::send;

static std::string model() { return rty::narrow(app_test::root_dir()) + "\\models\\ggml-small-q5_1.bin"; }
static std::string sample(const char* name) {
    return rty::narrow(app_test::root_dir()) + "\\plugins\\whisper\\whisper.cpp\\samples\\" + name;
}

// The JFK quote, whatever the punctuation (clip boundaries add some) and case.
static void assert_jfk(const std::string& reply) {
    std::string words;
    for (char c : reply)
        if (!ispunct((unsigned char)c)) words += (char)tolower((unsigned char)c);
    TEST_ASSERT_TRUE_MESSAGE(words.find("ask not what your country can do for you") != std::string::npos,
                             reply.c_str());
}

static void start() {
    if (GetFileAttributesW(rty::widen(model()).c_str()) == INVALID_FILE_ATTRIBUTES)
        TEST_IGNORE_MESSAGE("no models\\ggml-small-q5_1.bin");
    app_test::start_app("whisper", false, L"plugins");
    EXPECT("ok log-level=debug", "log-level debug");
}

static void test_vram_guard() {
    start();
    // Asking to keep more free than the card has must refuse the GPU load.
    EXPECT("ok vram_reserve_mb=16384", "plugin-setting whisper-engine vram_reserve_mb 16384");
    EXPECT("err not loaded", "model whisper-engine " + model());
    EXPECT_LOG("not loading on .*kept free");
}

static void test_gpu_transcribes() {
    start();
    EXPECT("ok loaded", "model whisper-engine " + model());
    EXPECT_LOG(R"(device Vulkan0: .*MB free of \d+ MB)");
    EXPECT_LOG("using .*: needs");  // auto picks the discrete GPU
    EXPECT_LOG(R"(VRAM used by the model: \d+ MB)");
    EXPECT_LOG(R"(loaded .*ggml-small-q5_1\.bin on the GPU)");
    auto t0 = std::chrono::steady_clock::now();
    assert_jfk(send("transcribe whisper-engine " + sample("jfk.wav")));
    std::printf("GPU: %lld ms for 11 s of audio\n",
                (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0)
                    .count());
    EXPECT_LOG(R"(language: clip says en \d+%, tracked en \d+% -> en)");
    assert_jfk(send("transcribe whisper-engine " + sample("jfk.mp3")));  // decoded and resampled by miniaudio
    // The detector's clips; 800 ms post keeps JFK's phrases together (200 ms splits them).
    EXPECT("ok post_ms=800", "plugin-setting listening post_ms 800");
    assert_jfk(std::regex_replace(send("detect whisper-engine " + sample("jfk.wav")),
                                  std::regex(R"( \| [0-9.]+s \+[0-9.]+s speech=\d+ms( cont)?:)"), ""));
    EXPECT("err can't decode it",
           "transcribe whisper-engine " + rty::narrow(app_test::root_dir()) + "\\CMakeLists.txt");
}

static void test_second_gpu() {
    start();
    std::smatch m;
    std::string log = app_test::run_log();
    if (!std::regex_search(log, m, std::regex("device (Vulkan1: [^,]+)"))) TEST_IGNORE_MESSAGE("only one GPU");
    std::string second = m[1];
    EXPECT("ok device=" + second, "plugin-setting whisper-engine device " + second);
    EXPECT("ok loaded", "model whisper-engine " + model());
    EXPECT_LOG("whisper_backend_init_gpu: using Vulkan1 backend");
    assert_jfk(send("transcribe whisper-engine " + sample("jfk.wav")));
}

static void test_cpu_transcribes() {
    start();
    EXPECT("err device must be one of: auto cpu", "plugin-setting whisper-engine device Vulkan9: no such card");
    EXPECT("ok loaded", "model whisper-engine " + model());
    EXPECT("ok device=cpu", "plugin-setting whisper-engine device cpu");
    EXPECT("ok loaded", "model whisper-engine " + model());
    EXPECT_LOG("model unloaded, its memory freed");  // the GPU model went first
    EXPECT_LOG(R"(loaded .*ggml-small-q5_1\.bin on the CPU)");
    auto t0 = std::chrono::steady_clock::now();
    assert_jfk(send("transcribe whisper-engine " + sample("jfk.wav")));
    std::printf("CPU: %lld ms for 11 s of audio\n",
                (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0)
                    .count());
    EXPECT("ok", "quit");
    TEST_ASSERT_EQUAL(0, app_test::wait_exit(20000));
    EXPECT_LOG("model unloaded, its memory freed");  // at exit too
}

// "Use the graphics card" changed while listening: the model moves at once, and listening goes on.
static void test_device_change_reloads() {
    start();
    // Waits until the run log has text, then for listening to go on.
    auto listening_after = [](const char* text) {
        auto there = [&] { return app_test::run_log().find(text) != std::string::npos; };
        for (int i = 0; i < 300 && !there(); ++i) Sleep(100);
        TEST_ASSERT_TRUE_MESSAGE(there(), text);
        for (int i = 0; i < 50 && !app_test::starts_with(send("live state"), "ok running=1"); ++i) Sleep(100);
        EXPECT("ok running=1", "live state");
    };
    EXPECT("ok device=cpu", "plugin-setting whisper-engine device cpu");
    EXPECT("ok model=ggml-small-q5_1.bin", "plugin-setting input model ggml-small-q5_1.bin");
    EXPECT("ok listen=true", "plugin-setting input listen true");
    listening_after("ggml-small-q5_1.bin on the CPU");
    EXPECT("ok device=auto", "plugin-setting whisper-engine device auto");
    listening_after("ggml-small-q5_1.bin on the GPU");
}

RTY_APP_TESTS(RUN_TEST(test_vram_guard); RUN_TEST(test_gpu_transcribes); RUN_TEST(test_second_gpu);
              RUN_TEST(test_cpu_transcribes); RUN_TEST(test_device_change_reloads);)
