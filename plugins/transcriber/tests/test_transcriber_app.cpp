// The transcriber in the real app: switched on and recording over IPC, checked by the files it writes.
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>
#include "app_test.h"
#include "rty/core/audio_file.h"
#include "talk.h"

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
