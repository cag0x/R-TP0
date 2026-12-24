// Unit test for the INI settings files.
#include "rty/core/settings.h"
#include <windows.h>
#include <filesystem>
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
    for (const char* k : {"prefix", "quote", "lines", "plain", "empty"})
        ASSERT_STR(get(out, "page", k), get(back, "page", k));
    ASSERT_STR("changed", get(back, "page", "plain"));  // overwritten in place
}
// #215: every blank inih strips at a value's ends survives, not only spaces and tabs.
static void test_all_blanks_at_the_ends_kept() {
    std::string why;
    for (std::string v : {"a\f", "\va", "[ \f", "\t"}) {
        Ini o, b;
        o.set("page", "k", v);
        TEST_ASSERT_TRUE_MESSAGE(b.parse(o.text(), why), why.c_str());
        TEST_ASSERT_TRUE_MESSAGE(get(b, "page", "k") == v, o.text().c_str());
    }
}
static void test_valid_keys() {
    using rty::settings::valid_key;
    for (const char* k : {"font_size", "on-screen", "model.size", "Ses"}) TEST_ASSERT_TRUE_MESSAGE(valid_key(k), k);
    for (const char* k : {"", "a=b", "a:b", "#k", ";k", "[k]", "a\nb", " k", "k\t"})
        TEST_ASSERT_FALSE_MESSAGE(valid_key(k), k);
}
// #218: a file with a bad line keeps its good values, and is copied to .bad before it is written again; a key that
// can't be kept is refused.
static void test_damaged_file_kept_as_bad() {
    wchar_t tmp[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    std::wstring dir = std::wstring(tmp) + L"rty-test-settings-bad", path = dir + L"\\settings.ini";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    const std::string text = "[style]\nfont_size 28\ntext_color=#FFFFFFFF\n";
    FILE* f = _wfopen(path.c_str(), L"wb");
    fwrite(text.data(), 1, text.size(), f);
    fclose(f);
    rty::logging::Logger log("test");
    {
        rty::settings::Store store(path, log);
        ASSERT_STR("#FFFFFFFF", store.get("style", "text_color", ""));  // the good line is used
        TEST_ASSERT_FALSE(std::filesystem::exists(path + L".bad"));     // nothing written yet
        store.set("style", "a=b", "1");                                 // refused: nothing written
        TEST_ASSERT_FALSE(store.has("style", "a=b"));
        TEST_ASSERT_FALSE(std::filesystem::exists(path + L".bad"));
        store.set("style", "outline", "2");
        store.set("style", "outline", "3");
    }
    std::string bad;
    if (FILE* b = _wfopen((path + L".bad").c_str(), L"rb")) {
        char buf[256];
        bad.assign(buf, fread(buf, 1, sizeof buf, b));
        fclose(b);
    }
    ASSERT_STR(text, bad);  // the original, once: not overwritten by the second save
    Ini now;
    std::string why;
    TEST_ASSERT_TRUE_MESSAGE(now.load(path, why), why.c_str());
    ASSERT_STR("3", get(now, "style", "outline"));
    std::filesystem::remove_all(dir);
}
// Files: saved through a temp file, folders made, a missing file is empty, a non-ASCII path works.
static void test_files_save_and_load() {
    wchar_t tmp[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    std::wstring dir = std::wstring(tmp) + L"rty-test-settings-ç", path = dir + L"\\sub\\settings.ini";
    std::filesystem::remove_all(dir);
    Ini file, out = written();
    std::string why;
    TEST_ASSERT_TRUE_MESSAGE(file.load(path, why), why.c_str());
    ASSERT_STR("", file.text());
    TEST_ASSERT_TRUE_MESSAGE(out.save(path, why), why.c_str());
    TEST_ASSERT_TRUE_MESSAGE(file.load(path, why), why.c_str());
    ASSERT_STR(out.text(), file.text());
    std::filesystem::remove_all(dir);
}

RTY_TESTS(RUN_TEST(test_reads_a_value); RUN_TEST(test_hash_inside_value_kept);
          RUN_TEST(test_semicolon_inside_value_kept); RUN_TEST(test_missing_key); RUN_TEST(test_bad_line_refused);
          RUN_TEST(test_written_in_order); RUN_TEST(test_round_trip); RUN_TEST(test_files_save_and_load);
          RUN_TEST(test_all_blanks_at_the_ends_kept); RUN_TEST(test_valid_keys);
          RUN_TEST(test_damaged_file_kept_as_bad);)
