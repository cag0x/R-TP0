// The example plugins (examples/) loaded and run in the real app, so that a change of the plugin interface that breaks
// one fails here. No GPU, model or audio device: the results come over IPC, or from r-tp0-bench with a made-up sound.
#include <windows.h>
#include <tlhelp32.h>
#include <chrono>
#include <cmath>
#include <random>
#include "app_test.h"
#include "rty/core/audio_file.h"

using app_test::send;

static void start_examples(const std::string& name, bool keep = false) {
    app_test::start_app("examples-" + name, keep, L"example-plugins");
}

// Waits up to 5 s for a reply or a file's text.
template <class Get>
static void wait_for(const std::string& want, Get get) {
    auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    std::string got;
    while ((got = get()) != want && std::chrono::steady_clock::now() < end) Sleep(20);
    ASSERT_STR(want, got);
}

// The steps of the guide (docs/pages/writing_a_plugin.md, "Try it"), in its order; then off, and a restart.
static void test_hello_world() {
    start_examples("hello-world");
    EXPECT_HAS("hello-world output 1.0", "plugins");
    EXPECT("ok hello-world running", "output hello-world on");
    EXPECT("ok", "debug-log-has Hello, world");  // start() had the default greeting
    EXPECT("ok", "result final Testing one two");
    EXPECT("ok", "debug-log-has Hello: Testing one two");
    EXPECT("ok greeting=Hi", "plugin-setting hello-world greeting Hi");
    EXPECT("ok", "result partial not settled yet");
    EXPECT("ok", "result final Testing three");
    EXPECT("ok", "debug-log-has Hi: Testing three");
    TEST_ASSERT_FALSE_MESSAGE(app_test::log_has("Hi: not settled yet"), "a partial result was logged");
    EXPECT("ok", "output hello-world off");
    EXPECT("ok", "debug-log-has goodbye");
    EXPECT("ok", "result final Nobody hears this");
    TEST_ASSERT_FALSE_MESSAGE(app_test::log_has("Hi: Nobody hears this"), "a result while the output is off");
    app_test::stop_app();
    start_examples("hello-world", true);  // the greeting was saved
    EXPECT("ok hello-world running", "output hello-world on");
    EXPECT("ok", "debug-log-has Hi, world");
}

// As if the shortcut the plugin registered was pressed: Windows posts WM_HOTKEY to the thread that registered it. No
// key is pressed for real, so nothing reaches whatever the user is typing in.
static void press_plugin_shortcut() {
    HANDLE all = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    THREADENTRY32 t{};
    t.dwSize = sizeof t;
    for (BOOL more = Thread32First(all, &t); more; more = Thread32Next(all, &t))
        if (t.th32OwnerProcessID == app_test::g_proc.dwProcessId) PostThreadMessageW(t.th32ThreadID, WM_HOTKEY, 1, 0);
    CloseHandle(all);
}

// Every kind of field is on the page and takes a value, the values do what the page says, the shortcut flips the Pause
// switch, and the plugin's own data is kept.
static void test_settings_tour() {
    start_examples("settings-tour");
    EXPECT("ok", "debug-log-has start number 1");
    EXPECT("ok shortcut=", "plugin-setting settings-tour shortcut");  // none by default: it can't clash with a game's
    TEST_ASSERT_EQUAL_STRING("ok shortcut=", send("plugin-setting settings-tour shortcut").c_str());
    EXPECT_HAS("type=int | label=Repeat", "plugin-field settings-tour repeat");
    EXPECT_HAS("unit=× | style=slider", "plugin-field settings-tour repeat");
    EXPECT_HAS("depends_on=numbered", "plugin-field settings-tour first");
    EXPECT_HAS("advanced=1", "plugin-field settings-tour least_sure");
    EXPECT_HAS("labels=As they are;Capitals", "plugin-field settings-tour letters");
    EXPECT_HAS("filter=Text file|*.txt;*.md", "plugin-field settings-tour file");

    EXPECT("ok settings-tour running", "output settings-tour on");
    EXPECT("ok", "debug-log-has color = \"#FFFFFFFF\"");
    EXPECT("ok", "result final plain");
    EXPECT("ok", "debug-log-has Heard: plain");
    for (std::string set : {"prefix Now", "letters upper", "repeat 2", "longest 40", "numbered true", "color #FF8000C0",
                            "folder C:\\", "file C:\\notes.txt", "least_sure 50"})
        EXPECT("ok", "plugin-setting settings-tour " + set);
    EXPECT("ok", "result final \xC3\xA9t\xC3\xA9 and everything after it, which is too long for one line");
    EXPECT("ok", "debug-log-has 1. Now: \xC3\x89T\xC3\x89 AND EVERYTHING AFTER IT, WHICH IS TO");
    TEST_ASSERT_FALSE_MESSAGE(app_test::log_has("WHICH IS TOO"), "the longest line is 40 letters");

    EXPECT("ok shortcut=Ctrl+Alt+Shift+F24", "plugin-setting settings-tour shortcut Ctrl+Alt+Shift+F24");
    press_plugin_shortcut();
    wait_for("ok paused=true", [] { return send("plugin-setting settings-tour paused"); });
    EXPECT("ok", "result final Nobody logs this");
    press_plugin_shortcut();
    wait_for("ok paused=false", [] { return send("plugin-setting settings-tour paused"); });
    EXPECT("ok", "result final the end");
    EXPECT("ok", "debug-log-has 2. Now: THE END");
    TEST_ASSERT_FALSE_MESSAGE(app_test::log_has("NOBODY"), "logged while paused");

    EXPECT("ok", "output settings-tour off");  // keeps the number of lines in its own folder
    ASSERT_STR("3\r\n", app_test::read_file(app_test::g_settings + L"\\plugins\\settings-tour\\lines-logged.txt"));
    app_test::stop_app();
    start_examples("settings-tour", true);
    EXPECT("ok", "debug-log-has start number 2");
    EXPECT("ok letters=upper", "plugin-setting settings-tour letters");
}

// The file holds what the subtitle shows, follows the subtitle's settings, and is gone when the output is off. Without
// a folder, or with a file that's already there, the output doesn't start, says why, and leaves that file alone.
static void test_subtitle_file() {
    start_examples("subtitle-file");
    EXPECT("err", "output subtitle-file on");
    EXPECT("ok", "debug-log-has no folder yet: choose one");
    EXPECT_HAS("subtitle-file 1.0 couldn't start, see the log", "outputs");

    std::wstring dir = app_test::g_settings + L"\\obs", path = dir + L"\\subtitle.txt";
    std::filesystem::create_directory(dir);
    EXPECT("ok", "plugin-setting subtitle-file folder " + rty::narrow(dir));
    TEST_ASSERT_TRUE(app_test::write_file(path, "the user's own"));
    EXPECT("err", "output subtitle-file on");
    EXPECT("ok", "debug-log-has subtitle.txt is already there: delete it, or choose another name");
    ASSERT_STR("the user's own", app_test::read_file(path));
    std::filesystem::remove(path);

    EXPECT("ok sentences=2", "set sentences 2");
    EXPECT("ok linger_ms=0", "set linger_ms 0");  // sentences stay
    EXPECT("ok subtitle-file running", "output subtitle-file on");
    auto file = [&] { return app_test::read_file(path); };
    EXPECT("ok", "result final One. Two.");
    wait_for("One.\nTwo.", file);
    EXPECT("ok", "result partial and thr");  // partial results show too
    wait_for("One.\nTwo.\nand thr", file);
    EXPECT("ok", "result final Three.");  // the newest two, and nothing left of the longer text before
    wait_for("Two.\nThree.", file);
    EXPECT("ok linger_ms=500", "set linger_ms 500");
    EXPECT("ok", "result final Four.");
    wait_for("Four.", file);  // the oldest goes first...
    wait_for("", file);       // ...then the last
    EXPECT("ok", "output subtitle-file off");
    TEST_ASSERT_FALSE_MESSAGE(std::filesystem::exists(path), "the file is still there");
}

// A sound for the bench: four beeps of 1 s, each after 2 s of hiss. Saved once per run.
static std::string beeps_wav() {
    std::vector<float> samples(16000 * 14);
    std::mt19937 random(1);
    std::uniform_real_distribution<float> hiss(-0.06f, 0.06f);  // a mean level of 3 %
    for (size_t i = 0; i < samples.size(); ++i) {
        bool beep = i / 16000 % 3 == 2 && i < 16000 * 12;
        samples[i] = hiss(random) + (beep ? 0.5f * (float)std::sin(i * 2 * 3.14159265 * 300 / 16000) : 0.0f);
    }
    std::string path = app_test::tmp("examples-beeps.wav"), why;
    TEST_ASSERT_TRUE_MESSAGE(rty::audio::write_wav(rty::widen(path), samples, why), why.c_str());
    return path;
}

// What r-tp0-bench prints for the beeps, with the example plugins and these arguments.
static std::string bench(const std::string& args) {
    std::string build = rty::narrow(app_test::build_dir()),
                line = "\"\"" + build + "\\r-tp0-bench.exe\" --plugin-dir \"" + build +
                       "\\example-plugins\" --settings-dir \"" + app_test::tmp("examples-bench") + "\" " + args +
                       " \"" + beeps_wav() + "\" 2>&1\"";
    std::string out;
    FILE* p = _popen(line.c_str(), "r");
    TEST_ASSERT_NOT_NULL(p);
    for (char buf[4096]; fgets(buf, sizeof buf, p);) out += buf;
    _pclose(p);
    return out;
}

// Every "name":<number> in a JSON text, in order.
static std::vector<int> numbers(const std::string& json, const std::string& name) {
    std::vector<int> out;
    std::regex number("\"" + name + "\":(-?\\d+)");
    for (std::sregex_iterator m(json.begin(), json.end(), number), end; m != end; ++m)
        out.push_back(std::stoi((*m)[1]));
    return out;
}

static size_t count_of(const std::string& text, const std::string& part) {
    size_t n = 0;
    for (size_t at = 0; (at = text.find(part, at)) != std::string::npos; at += part.size()) ++n;
    return n;
}

static void test_fixed_text_engine() {
    std::filesystem::create_directory(app_test::build_dir() + L"\\tmp");
    std::wstring models = app_test::build_dir() + L"\\tmp\\examples-models";
    std::filesystem::create_directory(models);
    std::string model = rty::narrow(models) + "\\fixed-text-demo.bin";
    TEST_ASSERT_TRUE(app_test::write_file(rty::widen(model), "Hello there.\nThis text is always the same.\n"));

    // In the app: its model is found, its language is for Home, and a model that can't be read is refused with a
    // reason.
    app_test::start_app("examples-engine", false, L"example-plugins", L"--debug --models-dir \"" + models + L"\"");
    EXPECT_HAS("fixed-text-engine engine 1.0", "plugins");
    EXPECT_HAS("\"name\":\"fixed-text-demo\",\"on_disk\":true", "models");
    EXPECT_HAS("primary=1", "plugin-field fixed-text-engine language");
    EXPECT("err load failed", "plugin-test fixed-text-engine");  // it loads "", no file
    EXPECT("ok", "debug-log-has no text in the model file");
    app_test::stop_app();

    // In the bench: a sentence per clip, in order and from the start again, with the marks for tools/viewer.
    std::wstring trace = app_test::build_dir() + L"\\tmp\\examples-trace";
    std::filesystem::remove_all(trace);
    std::filesystem::create_directory(trace);
    std::string got = bench("--engine fixed-text-engine --detector level-detector --model \"" + model +
                            "\" --trace \"" + rty::narrow(trace) + "\"");
    TEST_ASSERT_EQUAL_MESSAGE(4, numbers(got, "start_ms").size(), got.c_str());
    TEST_ASSERT_TRUE_MESSAGE(got.find("\"text\":\"Hello there. This text is always the same. Hello there. This text is "
                                      "always the same.\"") != std::string::npos,
                             got.c_str());
    std::string marks;
    for (auto& f : std::filesystem::directory_iterator(trace)) marks += app_test::read_file(f.path());
    TEST_ASSERT_EQUAL(4, count_of(marks, "[\"fixed-text-engine/text\","));
    TEST_ASSERT_GREATER_OR_EQUAL(40, count_of(marks, "[\"fixed-text-engine/loudness\","));  // 4 clips of 1 s and more

    got = bench("--engine fixed-text-engine --model nope.bin");
    TEST_ASSERT_TRUE_MESSAGE(got.find("the model didn't load") != std::string::npos, got.c_str());
}

// The detector finds the four beeps and only them; set below the hiss it takes everything, unless the gate turns the
// hiss down first. The gate's delay is taken out: the beeps stay where they are.
static void test_level_detector_and_noise_gate() {
    std::filesystem::create_directory(app_test::build_dir() + L"\\tmp");
    const std::string model = app_test::tmp("examples-one-line.bin");
    TEST_ASSERT_TRUE(app_test::write_file(rty::widen(model), "Beep.\n"));
    const std::string base = "--engine fixed-text-engine --detector level-detector --model \"" + model + "\" ";
    auto speech_ms = [](const std::string& json) {
        int sum = 0;
        for (int ms : numbers(json, "speech_ms")) sum += ms;
        return sum;
    };
    std::string plain = bench(base), hiss = bench(base + "--set level-detector.level=2"),
                gated = bench(base + "--set level-detector.level=2 --denoiser noise-gate --set noise-gate.level=10");
    TEST_ASSERT_INT_WITHIN_MESSAGE(200, 4000, speech_ms(plain), plain.c_str());
    TEST_ASSERT_GREATER_THAN_MESSAGE(12000, speech_ms(hiss), hiss.c_str());
    TEST_ASSERT_INT_WITHIN_MESSAGE(400, 4000, speech_ms(gated), gated.c_str());
    auto ends = numbers(plain, "speech_end_ms"), gated_ends = numbers(gated, "speech_end_ms");
    TEST_ASSERT_EQUAL_MESSAGE(4, ends.size(), plain.c_str());
    TEST_ASSERT_EQUAL_MESSAGE(4, gated_ends.size(), gated.c_str());
    for (size_t i = 0; i < 4; ++i) {
        TEST_ASSERT_INT_WITHIN(60, 3000 * (int)(i + 1), ends[i]);
        TEST_ASSERT_INT_WITHIN(60, ends[i], gated_ends[i]);
    }
    std::string wrong = bench(base + "--set level-detector.level=0");  // the page's own limits hold here too
    TEST_ASSERT_TRUE_MESSAGE(wrong.find("must be a whole number from 1 to 100") != std::string::npos, wrong.c_str());
}

RTY_APP_TESTS(RUN_TEST(test_hello_world); RUN_TEST(test_settings_tour); RUN_TEST(test_subtitle_file);
              RUN_TEST(test_fixed_text_engine); RUN_TEST(test_level_detector_and_noise_gate);)
