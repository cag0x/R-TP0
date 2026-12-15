// Unit test for the ready-made setups (issue #80), against a fake app.
#include "rty/app/setups.h"
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include "rty_test.h"

using namespace rty::app;
static std::map<std::string, std::string> g_values;                          // "page.key" -> value
static std::set<std::string> g_on, g_installed{"on-screen", "transcriber"};  // no VRChat chatbox installed

static SetupTarget fake() {
    SetupTarget t;
    t.get = [](const std::string& page, const std::string& key, std::string& v) {
        auto it = g_values.find(page + "." + key);
        return it != g_values.end() ? (v = it->second, true) : false;
    };
    t.set = [](const std::string& page, const std::string& key, const std::string& v, std::string& why) {
        if (!g_values.count(page + "." + key)) return why = "no field", false;
        return g_values[page + "." + key] = v, true;
    };
    t.output_on = [](const std::string& o) { return g_on.count(o) > 0; };
    t.set_output = [](const std::string& o, bool on) {
        if (!g_installed.count(o)) return false;
        on ? (void)g_on.insert(o) : (void)g_on.erase(o);
        return true;
    };
    return t;
}

static void reset(std::vector<std::wstring> dirs = {}) {
    g_values = {{"input.source", "Microphone"}, {"listening.post_ms", "500"}, {"transcriber.recording", "false"}};
    g_on = {"on-screen"};
    init_setups(fake(), dirs, rty::logging::Logger("test"));
}

static void test_order_and_ids() {
    reset();
    auto all = setups();
    TEST_ASSERT_EQUAL(4, (int)all.size());
    const char* ids[] = {"games", "vrchat", "meetings", "custom"};
    for (int i = 0; i < 4; i++) ASSERT_STR(ids[i], all[i].id);
    ASSERT_STR("Games and videos", all[0].name);
    ASSERT_STR("My own settings", all[3].name);
    for (auto& s : all) TEST_ASSERT_FALSE(s.description.empty());
}

static void test_apply_and_match() {
    reset();
    ASSERT_STR("custom", current_setup());  // the source is a microphone: no setup's
    std::string why;
    TEST_ASSERT_TRUE(apply_setup("games", why));
    ASSERT_STR("Default output (what you hear)", g_values["input.source"]);
    ASSERT_STR("games", current_setup());
    TEST_ASSERT_TRUE(apply_setup("meetings", why));
    TEST_ASSERT_FALSE(g_on.count("on-screen"));
    TEST_ASSERT_TRUE(g_on.count("transcriber"));
    ASSERT_STR("true", g_values["transcriber.recording"]);
    ASSERT_STR("1000", g_values["listening.post_ms"]);
    ASSERT_STR("meetings", current_setup());
    g_values["transcriber.recording"] = "false";  // as after a restart: still Meetings
    ASSERT_STR("meetings", current_setup());
    TEST_ASSERT_EQUAL(1, (int)resume_setup().size());  // the next start turns Saving back on
    ASSERT_STR("true", g_values["transcriber.recording"]);
    TEST_ASSERT_EQUAL(0, (int)resume_setup().size());
    g_values["listening.post_ms"] = "700";  // a hand change
    ASSERT_STR("custom", current_setup());
}

static void test_missing_output_and_unknown() {
    reset();
    std::string why;
    TEST_ASSERT_FALSE(apply_setup("vrchat", why));  // the chatbox isn't installed: the rest is still set
    ASSERT_STR("outputs vrchat-osc", why);
    TEST_ASSERT_TRUE(g_on.count("on-screen"));
    TEST_ASSERT_TRUE(apply_setup("games", why));  // wants the chatbox off: not installed is fine
    TEST_ASSERT_TRUE(apply_setup("custom", why));
    ASSERT_STR("games", current_setup());
    TEST_ASSERT_FALSE(apply_setup("nope", why));
    ASSERT_STR("no setup named nope", why);
}

static void test_user_files() {
    wchar_t tmp[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    auto dir = std::filesystem::path(tmp) / L"rty-test-setups";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    std::ofstream(dir / "Stream.ini") << "[setup]\nname=Streaming\n[input]\nsource=Microphone\nmodel=big\n"
                                         "[outputs]\non-screen=true\n[languages]\nto=de\n";
    std::ofstream(dir / "games.ini") << "[setup]\nname=Taken\n";
    std::ofstream(dir / "custom.ini") << "[setup]\nname=Taken too\n";
    reset({dir.wstring()});
    auto all = setups();
    TEST_ASSERT_EQUAL(5, (int)all.size());
    ASSERT_STR("stream", all[3].id);
    ASSERT_STR("custom", all[4].id);
    ASSERT_STR("stream", current_setup());  // only source and outputs count; model and languages are left out
}

static void test_builtins_parse() {
    TEST_ASSERT_EQUAL(3, (int)builtin_setups().size());
    for (auto& p : builtin_setups()) TEST_ASSERT_FALSE(p.name.empty());
}

RTY_TESTS(RUN_TEST(test_order_and_ids); RUN_TEST(test_apply_and_match); RUN_TEST(test_missing_output_and_unknown);
          RUN_TEST(test_user_files); RUN_TEST(test_builtins_parse);)
