// Unit test for rty::app::report: the bug form's URL, its encoding, its title and its length cap.
#include "rty/app/report.h"
#include <string>
#include "rty_test.h"

using namespace rty::app::report;

static const std::string BASE = "https://github.com/cag0x/R-TP0/issues/new?template=bug.yml";

/// A query parameter's raw (still encoded) value, "" if absent.
static std::string param(const std::string& url, const std::string& name) {
    size_t at = url.find("&" + name + "=");
    if (at == std::string::npos) return "";
    at += name.size() + 2;
    return url.substr(at, url.find('&', at) - at);
}

static void test_encodes_everything_but_unreserved() {
    TEST_ASSERT_EQUAL_STRING("aZ09-_.~", encode("aZ09-_.~").c_str());
    TEST_ASSERT_EQUAL_STRING("a%20b%26c%3Dd%3F%23%2B%25%0A", encode("a b&c=d?#+%\n").c_str());
    TEST_ASSERT_EQUAL_STRING("%C3%BC%E2%80%BA", encode("\xC3\xBC\xE2\x80\xBA").c_str());  // ü ›, as UTF-8 bytes
}

static void test_title_is_the_first_line() {
    TEST_ASSERT_EQUAL_STRING("It stopped", title("\n  \r\n  It stopped  \r\nafter I changed the device").c_str());
    TEST_ASSERT_EQUAL_STRING("", title("  \n ").c_str());
}

static void test_title_at_most_80_characters() {
    std::string ok(80, 'a');
    TEST_ASSERT_EQUAL_STRING(ok.c_str(), title(ok).c_str());
    std::string long_one;
    for (int i = 0; i < 100; ++i) long_one += "\xC3\xBC";  // ü: two bytes, one character
    std::string want;
    for (int i = 0; i < 79; ++i) want += "\xC3\xBC";
    TEST_ASSERT_EQUAL_STRING((want + "\xE2\x80\xA6").c_str(), title(long_one).c_str());
}

static void test_fills_the_form_by_field_id() {
    std::string u = url("0.1.0", "It stopped\r\nafter a while", "R-TP0 0.1.0\r\nPlugins:\r\n  echo 1.0\r\n");
    TEST_ASSERT_EQUAL_STRING(BASE.c_str(), u.substr(0, BASE.size()).c_str());
    TEST_ASSERT_EQUAL_STRING("It%20stopped", param(u, "title").c_str());
    TEST_ASSERT_EQUAL_STRING("0.1.0", param(u, "version").c_str());
    TEST_ASSERT_EQUAL_STRING("It%20stopped%0Aafter%20a%20while", param(u, "what").c_str());  // \r\n sent as \n
    TEST_ASSERT_EQUAL_STRING("R-TP0%200.1.0%0APlugins%3A%0A%20%20echo%201.0%0A", param(u, "details").c_str());
}

/// Copy details' shape: a head, the plugins, then many settings.
static std::string long_details(int settings) {
    std::string d = "R-TP0 0.1.0\nWindows 11\n\nPlugins:\n  echo 1.0\n\nSettings:\n";
    for (int i = 0; i < settings; ++i) d += "  style.setting_" + std::to_string(i) + "=a value\n";
    return d;
}

static void test_short_enough_is_kept_whole() {
    std::string d = long_details(10);
    std::string u = url("0.1.0", "x", d);
    TEST_ASSERT_TRUE(u.size() <= MAX_URL);
    TEST_ASSERT_EQUAL_STRING(encode(d).c_str(), param(u, "details").c_str());
}

static void test_settings_cut_first() {
    std::string u = url("0.1.0", "What went wrong", long_details(400));
    TEST_ASSERT_TRUE_MESSAGE(u.size() <= MAX_URL, "under the cap");
    TEST_ASSERT_TRUE_MESSAGE(u.size() > MAX_URL - 200, "cut only as much as needed");
    std::string d = param(u, "details");
    TEST_ASSERT_TRUE_MESSAGE(d.find(encode("Plugins:\n  echo 1.0\n")) != std::string::npos, "plugins stay");
    TEST_ASSERT_TRUE_MESSAGE(d.find(encode("Settings:\n  style.setting_0=a value\n")) != std::string::npos,
                             "the first settings stay");
    TEST_ASSERT_TRUE_MESSAGE(d.find(encode("setting_399")) == std::string::npos, "the last ones go");
    std::string tail = encode("  (settings shortened)\n");
    TEST_ASSERT_EQUAL_STRING_MESSAGE(tail.c_str(), d.substr(d.size() - tail.size()).c_str(), "and it says so");
    TEST_ASSERT_EQUAL_STRING("What%20went%20wrong", param(u, "what").c_str());
}

static void test_what_cut_last() {
    std::string what;
    for (int i = 0; i < 2000; ++i) what += "\xC3\xBC ";  // 6000+ encoded bytes, more than fits
    std::string u = url("0.1.0", what, long_details(50));
    TEST_ASSERT_TRUE_MESSAGE(u.size() <= MAX_URL, "under the cap");
    std::string d = param(u, "details");
    TEST_ASSERT_TRUE_MESSAGE(d.find(encode("Plugins:")) != std::string::npos, "the details keep their head");
    std::string w = param(u, "what");
    TEST_ASSERT_TRUE_MESSAGE(w.size() > 100, "what went wrong keeps what fits");
    TEST_ASSERT_TRUE_MESSAGE(w.substr(w.size() - 3) != "%C3", "no half character");
    TEST_ASSERT_TRUE_MESSAGE(w.find("%C3%BC") == 0, "cut from the end");
}

static void test_cut_says_when_the_form_gets_only_the_start() {
    TEST_ASSERT_FALSE_MESSAGE(cut("0.1.0", "x", long_details(10)), "short: whole");
    TEST_ASSERT_TRUE_MESSAGE(cut("0.1.0", "x", long_details(400)), "settings shortened");
}

static void test_copied_text_is_whole_under_headings() {
    std::string d = long_details(400);  // too long for the link, but the copy keeps it all
    std::string t = text("It stopped\nafter a while\n\n", d);
    TEST_ASSERT_EQUAL_STRING("What went wrong:\r\nIt stopped\r\nafter a while\r\n\r\nDetails:\r\n",  // no title line
                             t.substr(0, t.find("Details:\r\n") + 10).c_str());
    TEST_ASSERT_TRUE_MESSAGE(t.find("setting_399") != std::string::npos, "nothing cut");
    TEST_ASSERT_TRUE_MESSAGE(t.find("\n\n") == std::string::npos && t.find("\r\r") == std::string::npos, "CR LF only");
    TEST_ASSERT_EQUAL_STRING_MESSAGE("\r\n", t.substr(t.size() - 2).c_str(), "one line end at the end");
    TEST_ASSERT_TRUE_MESSAGE(t.substr(t.size() - 4) != "\r\n\r\n", "no blank line at the end");
}

RTY_TESTS(RUN_TEST(test_encodes_everything_but_unreserved); RUN_TEST(test_title_is_the_first_line);
          RUN_TEST(test_title_at_most_80_characters); RUN_TEST(test_fills_the_form_by_field_id);
          RUN_TEST(test_short_enough_is_kept_whole); RUN_TEST(test_settings_cut_first); RUN_TEST(test_what_cut_last);
          RUN_TEST(test_cut_says_when_the_form_gets_only_the_start);
          RUN_TEST(test_copied_text_is_whole_under_headings);)
