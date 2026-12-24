// whisper.cpp and llama.cpp in one process, each in its own DLL with its own copy of ggml (issue #107): both answer as
// they do alone, in turns and at the same time, and both give their graphics memory back. Needs a Vulkan GPU,
// models\ggml-small-q5_1.bin and a language model, models\*.gguf (ignored without them).
#include <windows.h>
#include <filesystem>
#include <memory>
#include <thread>
#include "rty/bench/text_model.h"
#include "rty/core/audio_file.h"
#include "rty/core/gpu.h"
#include "rty/core/utf8.h"
#include "rty/plugins/loader.h"
#include "rty_test.h"

namespace fs = std::filesystem;
using rty::bench::Answer;
using rty::bench::TextModel;

static fs::path build_dir() {
    wchar_t exe[MAX_PATH];
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    return fs::path(exe).parent_path().parent_path();  // build\cross-tests
}

static long long used_mb() {
    auto gpu = rty::gpu_info();
    TEST_ASSERT_TRUE_MESSAGE(gpu, "no graphics card");
    return (long long)(gpu->used_bytes >> 20);
}

static const std::string PROMPT = "The capital of France is Paris. The capital of Italy is";

static std::string ask(TextModel& model) {
    Answer answer;
    std::string why;
    TEST_ASSERT_TRUE_MESSAGE(model.answer(PROMPT, 8, answer, why), why.c_str());
    return answer.text;
}

static std::string hear(rty::models::Engine& engine, const std::vector<float>& samples) {
    std::vector<rty::models::Result> results;
    engine.process(samples.data(), samples.size(), results);
    return rty::models::join_text(results);
}

static void test_both_in_one_process() {
    const fs::path models = build_dir().parent_path() / "models", speech = models / "ggml-small-q5_1.bin";
    fs::path language;
    std::error_code ec;
    for (auto& f : fs::directory_iterator(models, ec))
        if (f.path().extension() == ".gguf") language = f.path();
    if (!fs::exists(speech) || language.empty()) TEST_IGNORE_MESSAGE("no models\\ggml-small-q5_1.bin or *.gguf");
    std::vector<float> jfk;
    std::string why;
    TEST_ASSERT_TRUE_MESSAGE(
        rty::audio::read_file(build_dir().parent_path() / "plugins/whisper/whisper.cpp/samples/jfk.wav", jfk, why),
        why.c_str());

    static const rty::logging::Logger log("Test");
    HMODULE dll = LoadLibraryW((build_dir() / "rty-llama.dll").c_str());
    TEST_ASSERT_NOT_NULL(dll);
    auto create = (rty::bench::TextModelCreate)(void*)GetProcAddress(dll, rty::bench::TEXT_MODEL_CREATE);
    auto destroy = (rty::bench::TextModelDestroy)(void*)GetProcAddress(dll, rty::bench::TEXT_MODEL_DESTROY);
    rty::plugins::Loader plugins(log, (build_dir() / "tmp/text-model-settings").wstring());
    plugins.load_dir((build_dir() / "plugins").wstring());
    const auto* whisper = plugins.find("whisper-engine");
    TEST_ASSERT_NOT_NULL(whisper);

    long long start = used_mb();
    // Twice: what the first round leaves behind once (a driver's own memory) isn't a leak, more each time is.
    long long left[2];
    for (int round = 0; round < 2; ++round) {
        auto engine = plugins.create<rty::models::Engine>(*whisper);
        for (auto& f : engine.host->page()->fields) engine.host->page()->on_change(f.key, f.default_value);
        TEST_ASSERT_TRUE(engine.object->load(speech.wstring()));
        std::string heard = hear(*engine.object, jfk);
        TEST_ASSERT_TRUE_MESSAGE(heard.find("country") != std::string::npos, heard.c_str());
        long long with_whisper = used_mb();

        std::unique_ptr<TextModel, rty::bench::TextModelDestroy> text(create(log), destroy);
        TEST_ASSERT_TRUE(text->load(language.wstring()));
        std::string answered = ask(*text);
        TEST_ASSERT_TRUE_MESSAGE(answered.find("Rome") != std::string::npos, answered.c_str());
        long long with_both = used_mb();

        ASSERT_STR(heard, hear(*engine.object, jfk));  // whisper after llama
        std::string heard_too, answered_too;           // both at once
        std::thread other([&] { heard_too = hear(*engine.object, jfk); });
        for (int i = 0; i < 5; ++i) answered_too = ask(*text);
        other.join();
        ASSERT_STR(heard, heard_too);
        ASSERT_STR(answered, answered_too);

        text.reset();
        long long without_text = used_mb();
        ASSERT_STR(heard, hear(*engine.object, jfk));  // whisper after llama has gone
        engine = {};
        left[round] = used_mb();
        std::printf("graphics memory in MB: %lld, whisper %lld, both %lld, text model freed %lld, both freed %lld\n",
                    start, with_whisper, with_both, without_text, left[round]);
        TEST_ASSERT_GREATER_THAN(with_whisper + 100, with_both);
        TEST_ASSERT_LESS_THAN(with_whisper + 150, without_text);
    }
    TEST_ASSERT_LESS_THAN(start + 200, left[0]);
    TEST_ASSERT_LESS_THAN(left[0] + 20, left[1]);
}

RTY_TESTS(RUN_TEST(test_both_in_one_process);)
