// The transcriber in the real app: switched on and recording over IPC, checked by the files it writes.
#include <filesystem>
#include <fstream>
#include <map>
#include <regex>
#include <sstream>
#include "app_test.h"
#include "rty/app/ipc.h"
#include "rty/core/audio_file.h"
#include "talk.h"

using ::ipc_close;
using ::ipc_open;
using ::ipc_read;
using ::ipc_write;
using app_test::send;
using app_test::start_app;
using app_test::tmp;

// The recording's file with this extension in dir, read whole; "" if there's none.
static std::string read_file(const std::string& dir, const std::string& ext) {
    std::error_code ec;
    for (auto& f : std::filesystem::directory_iterator(rty::widen(dir), ec))
        if (f.path().extension() == rty::widen(ext)) {
            std::ifstream in(f.path(), std::ios::binary);
            std::stringstream s;
            s << in.rdbuf();
            return s.str();
        }
    return "";
}

RTY_APP_TEST(test_records_while_toggled_on) {
    start_app("transcriber", false, L"plugins");
    std::string dir = tmp("transcripts");
    std::error_code ec;
    std::filesystem::remove_all(rty::widen(dir), ec);
    EXPECT("ok recording=false", "plugin-setting transcriber recording");  // never resumed after a restart
    EXPECT("ok folder=" + dir, "plugin-setting transcriber folder " + dir);
    for (const char* f : {"vtt", "jsonl", "ass", "rst", "docx"})
        EXPECT(std::string("ok ") + f + "=true", std::string("plugin-setting transcriber ") + f + " true");
    std::string tmpl = tmp("transcript.md.inja");
    std::ofstream(std::filesystem::path(rty::widen(tmpl)), std::ios::binary)
        << "# {{ title }}\n{% for c in cues %}- {{ c.text }}\n{% endfor %}";
    EXPECT("ok template=" + tmpl, "plugin-setting transcriber template " + tmpl);
    EXPECT("ok transcriber running", "output transcriber on");
    EXPECT("ok", "result final Not recorded yet.");
    EXPECT("ok recording=true", "plugin-setting transcriber recording true");
    EXPECT("ok", "result final Hello there.");
    EXPECT("ok", "result partial not settled");
    EXPECT("ok", "result final Second line.");
    EXPECT("ok",
           "result final This third one is far too long for one line of a subtitle, so it is cut in two. The text file "
           "keeps it whole.");
    EXPECT("ok recording=false", "plugin-setting transcriber recording false");
    EXPECT("ok", "result final Not recorded any more.");
    std::string written = "ok";  // the writer is on its own thread: wait for its pass with all cues
    for (int i = 0; i < 40 && (written = send("debug-log-has recording stopped: 3 cues")) != "ok"; ++i) Sleep(50);
    ASSERT_STR("ok", written);
    ASSERT_STR(
        "Hello there.\nSecond line.\nThis third one is far too long for one line of a subtitle, so it is cut in two. "
        "The text file keeps it whole.\n",
        read_file(dir, ".txt"));
    std::string srt = read_file(dir, ".srt");
    TEST_ASSERT_TRUE_MESSAGE(srt.rfind("1\n00:00:", 0) == 0, srt.c_str());
    TEST_ASSERT_TRUE_MESSAGE(srt.find("Hello there.\n\n2\n") != std::string::npos, srt.c_str());
    TEST_ASSERT_TRUE_MESSAGE(srt.find("so it is cut in two.\n\n4\n") != std::string::npos, srt.c_str());
    TEST_ASSERT_TRUE(read_file(dir, ".vtt").rfind("WEBVTT\n\n", 0) == 0);
    TEST_ASSERT_TRUE(read_file(dir, ".jsonl").find("\"text\":\"Second line.\"}\n") != std::string::npos);
    TEST_ASSERT_TRUE(read_file(dir, ".ass").find(",,Hello there.\n") != std::string::npos);
    TEST_ASSERT_TRUE(read_file(dir, ".docx").rfind("PK", 0) == 0);  // a zip
    std::string md = read_file(dir, ".md");
    TEST_ASSERT_TRUE_MESSAGE(md.find("\n- Hello there.\n- Second line.\n") != std::string::npos, md.c_str());
    TEST_ASSERT_TRUE(read_file(dir, ".rst").rfind("Transcript 20", 0) == 0);
    EXPECT("ok", "debug-log-has recording to " + dir);
}

// Records a sound heard live into a new folder. Returns the start and end in ms of each line of its .srt.
static std::vector<std::pair<int, int>> srt_of_live(const std::string& folder, const std::string& wav, size_t lines) {
    std::string dir = tmp(folder), srt;
    std::error_code ec;
    std::filesystem::remove_all(rty::widen(dir), ec);
    EXPECT("ok folder=" + dir, "plugin-setting transcriber folder " + dir);
    EXPECT("ok recording=true", "plugin-setting transcriber recording true");
    EXPECT_HAS("ok running=1", "live feed " + wav);
    const std::regex times(R"((\d+):(\d+):(\d+),(\d+) --> (\d+):(\d+):(\d+),(\d+))");
    std::vector<std::pair<int, int>> out;
    // The file is written after every line. Waiting for them all first: a command overtakes results on their way.
    for (int i = 0; i < 100 && out.size() < lines; ++i, Sleep(100)) {
        srt = read_file(dir, ".srt");
        out.clear();
        for (std::sregex_iterator m(srt.begin(), srt.end(), times), end; m != end; ++m) {
            auto n = [&](int group) { return std::stoi((*m)[group]); };
            auto ms = [&](int g) { return ((n(g) * 60 + n(g + 1)) * 60 + n(g + 2)) * 1000 + n(g + 3); };
            out.push_back({ms(1), ms(5)});
        }
    }
    EXPECT("ok recording=false", "plugin-setting transcriber recording false");
    TEST_ASSERT_GREATER_OR_EQUAL_MESSAGE(lines, out.size(), srt.c_str());
    // The sound is heard all at once, so by the clock the first clip began long before the recording: it starts at 0,
    // and only the lines after it have their full length.
    TEST_ASSERT_EQUAL_MESSAGE(0, out[0].first, srt.c_str());
    for (size_t i = 1; i < out.size(); ++i) {
        TEST_ASSERT_GREATER_THAN_MESSAGE(out[i].first + 500, out[i].second, srt.c_str());  // a line has a length
        TEST_ASSERT_GREATER_OR_EQUAL_MESSAGE(out[i - 1].second, out[i].first, srt.c_str());
    }
    return out;
}

// Live listening (issue #153): the lines have their clips' lengths, also when saving starts after a while.
RTY_APP_TEST(test_live_times) {
    // The shipped transcriber with the test engine, in a folder of their own.
    std::wstring plugins = app_test::build_dir() + L"\\tmp\\transcriber-live-plugins";
    std::filesystem::create_directories(plugins);
    for (const wchar_t* dll : {L"\\plugins\\transcriber.dll", L"\\test-plugins\\echo-engine.dll"})
        std::filesystem::copy_file(app_test::build_dir() + dll,
                                   plugins + L"\\" + std::filesystem::path(dll).filename().wstring(),
                                   std::filesystem::copy_options::overwrite_existing);
    std::string wav = tmp("transcriber-talk.wav"), why;
    std::vector<float> talks;  // in one piece: without a sound device (CI) the stream restarts twice a second
    for (int i = 0; i < 4; ++i)
        for (float sample : talk()) talks.push_back(sample);
    TEST_ASSERT_TRUE_MESSAGE(rty::audio::write_wav(rty::widen(wav), talks, why), why.c_str());
    start_app("transcriber-live", false, L"tmp\\transcriber-live-plugins");
    EXPECT("ok transcriber running", "output transcriber on");
    EXPECT_HAS("ok running=1", "live start echo-engine");
    auto first = srt_of_live("transcripts-live", wav, 4);
    TEST_ASSERT_INT_WITHIN(100, 4000, first[2].first - first[1].first);  // as far apart as they were heard
    auto later = srt_of_live("transcripts-live-later", wav, 4);          // 16 s into the stream
    TEST_ASSERT_LESS_THAN(8000, later[1].first);                         // near the start of its own recording
    EXPECT_HAS("ok running=0", "live stop");
}

// The shipped transcriber and the test engine, in tmp\transcriber-stop-plugins: for live listening.
// @return The folder, for start_app().
static std::wstring stop_plugins() {
    std::wstring plugins = app_test::build_dir() + L"\\tmp\\transcriber-stop-plugins";
    std::filesystem::create_directories(plugins);
    for (const wchar_t* dll : {L"\\plugins\\transcriber.dll", L"\\test-plugins\\echo-engine.dll"})
        std::filesystem::copy_file(app_test::build_dir() + dll,
                                   plugins + L"\\" + std::filesystem::path(dll).filename().wstring(),
                                   std::filesystem::copy_options::overwrite_existing);
    return L"tmp\\transcriber-stop-plugins";
}

// Listening is stopped in mid-sentence (#175): what was said before Stop is still written to the recording, and isn't
// counted as shown.
RTY_APP_TEST(test_listening_stopped_in_mid_talk) {
    std::string wav = tmp("transcriber-cut.wav"), dir = tmp("transcripts-stop"), why;
    std::vector<float> said = talk();
    said.resize(26000);  // 1 s of quiet, then 0.6 s of syllables: cut off while talking
    TEST_ASSERT_TRUE_MESSAGE(rty::audio::write_wav(rty::widen(wav), said, why), why.c_str());
    std::error_code ec;
    std::filesystem::remove_all(rty::widen(dir), ec);
    start_app("transcriber-stop", false, stop_plugins());
    EXPECT("ok transcriber running", "output transcriber on");
    EXPECT("ok folder=" + dir, "plugin-setting transcriber folder " + dir);
    EXPECT("ok recording=true", "plugin-setting transcriber recording true");
    EXPECT_HAS("ok running=1", "live start echo-engine");
    EXPECT_HAS("ok running=1", "live feed " + wav);
    EXPECT_HAS("ok running=0", "live stop");
    std::string txt;
    for (int i = 0; i < 100 && (txt = read_file(dir, ".txt")).empty(); ++i) Sleep(50);
    TEST_ASSERT_TRUE_MESSAGE(txt.rfind("echo ", 0) == 0, txt.c_str());  // the echo engine's text for the clip
    EXPECT("ok", "live heard");                                         // late: not for the screen
    EXPECT("ok", "debug-log-has what was said before is still written down");
}

// Quitting in mid-sentence (#175): what was said before is still written to the recording.
RTY_APP_TEST(test_quit_in_mid_talk) {
    std::string wav = tmp("transcriber-cut.wav"), dir = tmp("transcripts-quit"), why;
    std::vector<float> said = talk();
    said.resize(26000);  // 1 s of quiet, then 0.6 s of syllables: cut off while talking
    TEST_ASSERT_TRUE_MESSAGE(rty::audio::write_wav(rty::widen(wav), said, why), why.c_str());
    std::error_code ec;
    std::filesystem::remove_all(rty::widen(dir), ec);
    start_app("transcriber-quit", false, stop_plugins());
    EXPECT("ok transcriber running", "output transcriber on");
    EXPECT("ok folder=" + dir, "plugin-setting transcriber folder " + dir);
    EXPECT("ok recording=true", "plugin-setting transcriber recording true");
    EXPECT_HAS("ok running=1", "live start echo-engine");
    EXPECT_HAS("ok running=1", "live feed " + wav);
    EXPECT("ok", "quit");
    TEST_ASSERT_EQUAL(0, app_test::wait_exit(9000));
    std::string txt = read_file(dir, ".txt");
    TEST_ASSERT_TRUE_MESSAGE(txt.rfind("echo ", 0) == 0, txt.c_str());  // the echo engine's text for the clip
}

// Recording is turned off in mid-talk (issue #16): the clip's text comes later. What was said before is added to the
// files, what came after isn't, and a recording started meanwhile gets the rest.
RTY_APP_TEST(test_stopped_in_mid_talk) {
    start_app("transcriber-late", false, L"plugins");
    const std::string first = tmp("transcripts-late-1"), second = tmp("transcripts-late-2");
    std::error_code ec;
    for (auto& dir : {first, second}) std::filesystem::remove_all(rty::widen(dir), ec);
    EXPECT("ok transcriber running", "output transcriber on");
    std::string line;
    uintptr_t proxy = ipc_open("results proxy 5000");  // gives the results the times they'd have when heard
    TEST_ASSERT_TRUE(ipc_read(proxy, line, 2000));
    int id = 0;
    auto heard = [&](const std::string& text, int start, int end) {
        EXPECT("ok", "result final " + text);
        TEST_ASSERT_TRUE(ipc_read(proxy, line, 2000));
        ipc_write(proxy, "{\"id\":" + std::to_string(++id) + ",\"start_ms\":" + std::to_string(start) +
                             ",\"end_ms\":" + std::to_string(end) + "}");
    };
    auto becomes = [](const std::string& dir, const std::string& want) {
        std::string is;
        for (int i = 0; i < 100 && (is = read_file(dir, ".txt")) != want; ++i) Sleep(50);
        ASSERT_STR(want, is);
    };
    EXPECT("ok folder=" + first, "plugin-setting transcriber folder " + first);
    EXPECT("ok recording=true", "plugin-setting transcriber recording true");
    heard("Settled.", 0, 100);
    becomes(first, "Settled.\n");
    EXPECT("ok recording=false", "plugin-setting transcriber recording false");
    EXPECT("ok folder=" + second, "plugin-setting transcriber folder " + second);
    EXPECT("ok recording=true", "plugin-setting transcriber recording true");
    heard("This one was going on at the stop. This one came long after it.", 100, 20000);
    becomes(first, "Settled.\nThis one was going on at the stop.\n");
    becomes(second, "This one came long after it.\n");
    EXPECT("ok recording=false", "plugin-setting transcriber recording false");
    heard("Nobody wanted this in a file.", 60000, 65000);  // a clip from after the stop
    heard("Nor this.", 65000, 66000);
    ipc_close(proxy);
    Sleep(300);
    becomes(first, "Settled.\nThis one was going on at the stop.\n");
    becomes(second, "This one came long after it.\n");
}

// The names of dir's files that end in ext, with their text.
static std::map<std::string, std::string> files_of(const std::string& dir, const std::string& ext) {
    std::map<std::string, std::string> out;
    std::error_code ec;
    for (auto& f : std::filesystem::directory_iterator(rty::widen(dir), ec)) {
        std::string name = rty::narrow(f.path().filename().wstring());
        if (name.size() < ext.size() || name.compare(name.size() - ext.size(), ext.size(), ext) != 0) continue;
        std::ifstream in(f.path(), std::ios::binary);
        std::stringstream s;
        s << in.rdbuf();
        out[name] = s.str();
    }
    return out;
}

// Saving turned off and on again within a second, as a double press of the shortcut does (#237): each recording gets
// files of its own, and the one stopped keeps its text.
RTY_APP_TEST(test_quick_toggles_keep_every_recording) {
    start_app("transcriber-toggles", false, L"plugins");
    std::string dir = tmp("transcripts-toggles");
    std::error_code ec;
    std::filesystem::remove_all(rty::widen(dir), ec);
    EXPECT("ok folder=" + dir, "plugin-setting transcriber folder " + dir);
    EXPECT("ok transcriber running", "output transcriber on");
    EXPECT("ok recording=true", "plugin-setting transcriber recording true");
    EXPECT("ok", "result final Hello there.");
    auto with_text = [&] {
        int n = 0;
        for (auto& [name, text] : files_of(dir, ".txt")) n += text == "Hello there.\n";
        return n;
    };
    for (int i = 0; i < 100 && with_text() == 0; ++i) Sleep(50);
    for (int i = 0; i < 2; ++i) {
        EXPECT("ok recording=false", "plugin-setting transcriber recording false");
        EXPECT("ok recording=true", "plugin-setting transcriber recording true");
    }
    for (int i = 0; i < 100 && files_of(dir, ".txt").size() < 3; ++i) Sleep(50);
    Sleep(300);  // a write over the first one would come by now
    TEST_ASSERT_EQUAL_MESSAGE(3, (int)files_of(dir, ".txt").size(), "one file per recording");
    TEST_ASSERT_EQUAL_MESSAGE(1, with_text(), "the first recording keeps its text");
}

// A template whose output is text (`.j2`, `.jinja`, `.txt`) never takes the place of the plain-text file (#238).
RTY_APP_TEST(test_template_keeps_the_text_file) {
    start_app("transcriber-template", false, L"plugins");
    std::string dir = tmp("transcripts-template"), tmpl = tmp("notes.j2");
    std::error_code ec;
    std::filesystem::remove_all(rty::widen(dir), ec);
    std::ofstream(std::filesystem::path(rty::widen(tmpl)), std::ios::binary) << "Notes: {{ title }}";
    EXPECT("ok folder=" + dir, "plugin-setting transcriber folder " + dir);
    EXPECT("ok template=" + tmpl, "plugin-setting transcriber template " + tmpl);
    EXPECT("ok txt=true", "plugin-setting transcriber txt");
    EXPECT("ok transcriber running", "output transcriber on");
    EXPECT("ok recording=true", "plugin-setting transcriber recording true");
    EXPECT("ok", "result final Hello there.");
    EXPECT("ok recording=false", "plugin-setting transcriber recording false");
    std::string written = "ok";
    for (int i = 0; i < 40 && (written = send("debug-log-has recording stopped: 1 cues")) != "ok"; ++i) Sleep(50);
    ASSERT_STR("ok", written);
    auto txt = files_of(dir, ".txt");
    TEST_ASSERT_EQUAL_MESSAGE(2, (int)txt.size(), "the plain text and the template's");
    for (auto& [name, text] : txt) {
        bool from_template = name.find(".template.txt") != std::string::npos;
        ASSERT_STR(from_template ? "Notes: Transcript " + name.substr(0, name.find(".template.txt")) : "Hello there.\n",
                   text);
    }
}

// A player keeps the .srt open, so it can't be replaced (#242): that's said once, the other files go on, no
// half-written file is left in the folder, and once freed the .srt catches up without new text (#282). The test's own
// reads may block a write of the .txt too: that's tried again as well.
RTY_APP_TEST(test_a_locked_file_is_reported_once) {
    start_app("transcriber-locked", false, L"plugins");
    std::string dir = tmp("transcripts-locked");
    std::error_code ec;
    std::filesystem::remove_all(rty::widen(dir), ec);
    EXPECT("ok folder=" + dir, "plugin-setting transcriber folder " + dir);
    EXPECT("ok transcriber running", "output transcriber on");
    EXPECT("ok recording=true", "plugin-setting transcriber recording true");
    EXPECT("ok", "result final One.");
    auto file = [&](const std::string& ext) {
        for (auto& f : std::filesystem::directory_iterator(rty::widen(dir), ec))
            if (f.path().extension() == rty::widen(ext)) return f.path();
        return std::filesystem::path();
    };
    for (int i = 0; i < 100 && read_file(dir, ".txt") != "One.\n"; ++i) Sleep(50);
    // Open as a player does: reading and writing are shared, deleting (and so replacing) isn't.
    HANDLE srt = CreateFileW(file(".srt").c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                             OPEN_EXISTING, 0, nullptr);
    TEST_ASSERT_TRUE(srt != INVALID_HANDLE_VALUE);
    for (const char* text : {"Two.", "Three.", "Four."}) EXPECT("ok", std::string("result final ") + text);
    std::string txt;
    for (int i = 0; i < 100 && (txt = read_file(dir, ".txt")) != "One.\nTwo.\nThree.\nFour.\n"; ++i) Sleep(50);
    ASSERT_STR("One.\nTwo.\nThree.\nFour.\n", txt);
    Sleep(2500);  // a retry or more while the .srt is still held (#282)
    CloseHandle(srt);
    // Freed, the .srt catches up with no new text: a failed file is tried again (#282).
    std::string srt_text;
    for (int i = 0; i < 100 && (srt_text = read_file(dir, ".srt")).find("Four.") == std::string::npos; ++i) Sleep(50);
    TEST_ASSERT_TRUE_MESSAGE(srt_text.find("Four.") != std::string::npos, srt_text.c_str());
    std::string log = app_test::run_log();
    std::regex cant(R"(can't write .*\.srt)");
    TEST_ASSERT_EQUAL_MESSAGE(1, (int)std::distance(std::sregex_iterator(log.begin(), log.end(), cant), {}),
                              "the .srt's trouble is said once, however often it is tried");
    TEST_ASSERT_TRUE_MESSAGE(file(".tmp").empty(), "no .tmp left in the folder");
}
