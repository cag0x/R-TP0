// Unit test for the INI settings files.
#include "core/settings.h"
#include <windows.h>
#include "rty_test.h"

using rty::settings::Ini;
static std::string get(const Ini& ini, const char* s, const char* k) {
    std::string v;
    return ini.get(s, k, v) ? v : "<missing>";
}
static Ini parsed() {
    Ini ini;
    std::string why;
    TEST_ASSERT_TRUE_MESSAGE(
        ini.parse("; comment\n[style]\nfont_size = 28\ntext_color=#FFFFFFFF\n\n[input]\nsource=Mic: A; B\n", why),
        why.c_str());
    return ini;
}
static Ini written() {
    Ini out;
    out.set("page", "prefix", " > ");
    out.set("page", "quote", "\"hi\" \\ there");
    out.set("page", "lines", "one\ntwo");
    out.set("page", "plain", "Speakers (Realtek(R) Audio)");
    out.set("page", "empty", "");
    out.set("other", "x", "1");
    out.set("page", "plain", "changed");
    return out;
}

static void test_reads_a_value() { ASSERT_STR("28", get(parsed(), "style", "font_size")); }
static void test_hash_inside_value_kept() { ASSERT_STR("#FFFFFFFF", get(parsed(), "style", "text_color")); }
static void test_semicolon_inside_value_kept() { ASSERT_STR("Mic: A; B", get(parsed(), "input", "source")); }
static void test_missing_key() { ASSERT_STR("<missing>", get(parsed(), "style", "nope")); }
static void test_bad_line_refused() {
    Ini ini;
    std::string why;
    TEST_ASSERT_FALSE(ini.parse("[a]\nno equals sign\n", why));
    ASSERT_STR("can't read line 2", why);
}
static void test_written_in_order() {
    std::string text = written().text();
    TEST_ASSERT_TRUE_MESSAGE(text.rfind("[page]\nprefix=", 0) == 0, text.c_str());
    TEST_ASSERT_TRUE_MESSAGE(text.find("\n\n[other]\nx=1\n") != std::string::npos, text.c_str());
}
static void test_round_trip() {
    Ini out = written(), back;
    std::string why;
    TEST_ASSERT_TRUE_MESSAGE(back.parse(out.text(), why), why.c_str());
    for (const char* k : {"prefix", "quote", "lines", "plain", "empty"}) ASSERT_STR(get(out, "page", k), get(back, "page", k));
    ASSERT_STR("changed", get(back, "page", "plain"));  // overwritten in place
}
// Files: saved through a temp file, folders made, a missing file is empty, a non-ASCII path works.
static void test_files_save_and_load() {
    wchar_t tmp[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    std::wstring dir = std::wstring(tmp) + L"rty-test-settings-ç", path = dir + L"\\sub\\settings.ini";
    DeleteFileW(path.c_str());
    Ini file, out = written();
    std::string why;
    TEST_ASSERT_TRUE_MESSAGE(file.load(path, why), why.c_str());
    ASSERT_STR("", file.text());
    TEST_ASSERT_TRUE_MESSAGE(out.save(path, why), why.c_str());
    TEST_ASSERT_TRUE_MESSAGE(file.load(path, why), why.c_str());
    ASSERT_STR(out.text(), file.text());
    DeleteFileW(path.c_str());
    RemoveDirectoryW((dir + L"\\sub").c_str());
    RemoveDirectoryW(dir.c_str());
}

RTY_TESTS(
    RUN_TEST(test_reads_a_value);
    RUN_TEST(test_hash_inside_value_kept);
    RUN_TEST(test_semicolon_inside_value_kept);
    RUN_TEST(test_missing_key);
    RUN_TEST(test_bad_line_refused);
    RUN_TEST(test_written_in_order);
    RUN_TEST(test_round_trip);
    RUN_TEST(test_files_save_and_load);
)
