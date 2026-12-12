// The transcriber in the real app: switched on and recording over IPC, checked by the files it writes.
#include <filesystem>
#include <fstream>
#include <sstream>
#include "app_test.h"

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

static void test_records_while_toggled_on() {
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
    EXPECT("ok recording=false", "plugin-setting transcriber recording false");
    EXPECT("ok", "result final Not recorded any more.");
    std::string written = "ok";  // the writer is on its own thread: wait for its pass with both cues
    for (int i = 0; i < 40 && (written = send("debug-log-has recording stopped: 2 cues")) != "ok"; ++i) Sleep(50);
    ASSERT_STR("ok", written);
    ASSERT_STR("Hello there.\nSecond line.\n", read_file(dir, ".txt"));
    std::string srt = read_file(dir, ".srt");
    TEST_ASSERT_TRUE_MESSAGE(srt.rfind("1\n00:00:", 0) == 0, srt.c_str());
    TEST_ASSERT_TRUE_MESSAGE(srt.find("Hello there.\n\n2\n") != std::string::npos, srt.c_str());
    TEST_ASSERT_TRUE(read_file(dir, ".vtt").rfind("WEBVTT\n\n", 0) == 0);
    TEST_ASSERT_TRUE(read_file(dir, ".jsonl").find("\"text\":\"Second line.\"}\n") != std::string::npos);
    TEST_ASSERT_TRUE(read_file(dir, ".ass").find(",,Hello there.\n") != std::string::npos);
    TEST_ASSERT_TRUE(read_file(dir, ".docx").rfind("PK", 0) == 0);  // a zip
    std::string md = read_file(dir, ".md");
    TEST_ASSERT_TRUE_MESSAGE(md.find("\n- Hello there.\n- Second line.\n") != std::string::npos, md.c_str());
    TEST_ASSERT_TRUE(read_file(dir, ".rst").rfind("Transcript 20", 0) == 0);
    EXPECT("ok", "debug-log-has recording to " + dir);
}

RTY_APP_TESTS(RUN_TEST(test_records_while_toggled_on);)
