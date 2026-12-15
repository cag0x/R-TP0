// Unit test for the texts the user sees (issue #132): IDs, values, plurals, numbers, and languages from files.
#include "rty/core/lang.h"
#include <windows.h>
#include <filesystem>
#include <fstream>
#include "rty/core/settings.h"
#include "rty/core/utf8.h"
#include "rty_test.h"

using namespace rty;
using lang::Text;

static std::string say(const std::string& id, const std::vector<lang::Value>& values = {}) {
    return narrow(lang::text(id, values));
}

// Switches to a language with the texts of a file made from ini.
static bool use(const std::string& language, const std::string& ini, std::string& why) {
    std::filesystem::path file =
        std::filesystem::temp_directory_path() / (L"rty-test-lang-" + std::to_wstring(GetCurrentProcessId()) + L".ini");
    std::ofstream(file, std::ios::binary) << ini;
    bool ok = lang::set_language(language, file.wstring(), why);
    std::filesystem::remove(file);
    return ok;
}
static void use(const std::string& language, const std::string& ini) {
    std::string why;
    TEST_ASSERT_TRUE_MESSAGE(use(language, ini, why), why.c_str());
}
static void use_english() {
    std::string why;
    TEST_ASSERT_TRUE_MESSAGE(lang::set_language("en", L"", why), why.c_str());
}

static void test_english_from_the_start() { ASSERT_STR("Quit R-TP0", say("tray.quit")); }

static void test_builtin_files_are_valid() {
    TEST_ASSERT_FALSE(lang::builtin().empty());
    for (auto& b : lang::builtin()) {
        settings::Ini ini;
        std::string why;
        TEST_ASSERT_TRUE_MESSAGE(ini.parse(b.ini, why), (std::string(b.language) + ": " + why).c_str());
    }
}

static void test_unknown_id_shows_itself() {
    use_english();
    ASSERT_STR("tray.nope", say("tray.nope"));
    ASSERT_STR("nope", say("nope"));
    ASSERT_STR("", say(""));
}

// A value goes where the language puts it, also twice; one that isn't given, and braces in a value, stay.
static void test_values_in_any_order() {
    use("en", "[t]\na = {keys} for {action}\n");
    ASSERT_STR("Ctrl+L for Start", say("t.a", {{"keys", L"Ctrl+L"}, {"action", L"Start"}}));
    use("de", "[t]\na = {action} ({action}): {keys}\n");
    ASSERT_STR("Start (Start): Ctrl+L", say("t.a", {{"keys", L"Ctrl+L"}, {"action", L"Start"}}));
    ASSERT_STR("{keys} ({keys}): {keys}", say("t.a", {{"action", L"{keys}"}}));
    use("en", "[t]\na = open { and {name} and {\n");
    ASSERT_STR("open { and {name} and {", say("t.a"));
}

static void test_text_as_a_value() {
    use("de", "[t]\nstart = Starten\ntaken = {action}: belegt\n");
    Text taken{"t.taken", {{"action", Text{"t.start", {}}}}};
    ASSERT_STR("Starten: belegt", narrow(lang::text(taken)));
    use("en", "[t]\nstart = Start\ntaken = {action} is taken\n");  // the same Text, in another language
    ASSERT_STR("Start is taken", narrow(lang::text(taken)));
}

static void test_english_plurals() {
    use("en", "[t]\nn.one = {count} plugin\nn.other = {count} plugins\nm = {count} of them\n");
    ASSERT_STR("0 plugins", say("t.n", {{"count", 0}}));
    ASSERT_STR("1 plugin", say("t.n", {{"count", 1}}));
    ASSERT_STR("2 plugins", say("t.n", {{"count", 2}}));
    ASSERT_STR("1 of them", say("t.m", {{"count", 1}}));  // an entry without forms
}

// Through Windows' ICU: Russian has three forms, French says "one" for 0. An entry only English has gets English forms.
static void test_plurals_of_other_languages() {
    use("ru", "[t]\nn.one = {count} a\nn.few = {count} b\nn.many = {count} c\nn.other = {count} d\n");
    ASSERT_STR("21 a", say("t.n", {{"count", 21}}));
    ASSERT_STR("3 b", say("t.n", {{"count", 3}}));
    ASSERT_STR("11 c", say("t.n", {{"count", 11}}));
    use("ru", "[t]\nn.other = {count} d\n");  // a form that's missing: the one for the rest
    ASSERT_STR("3 d", say("t.n", {{"count", 3}}));
    use("fr", "[t]\nn.one = {count} a\nn.other = {count} b\n");
    ASSERT_STR("0 a", say("t.n", {{"count", 0}}));
    ASSERT_STR("2 b", say("t.n", {{"count", 2}}));
}

static void test_numbers() {
    const std::string ini = "[t]\nn = {n}\n";
    use("en", ini);
    ASSERT_STR("1,234,567", say("t.n", {{"n", 1234567}}));
    ASSERT_STR("1,234.5", say("t.n", {{"n", 1234.5, 1}}));
    ASSERT_STR("-0.50", say("t.n", {{"n", -0.5, 2}}));
    use("de", ini);
    ASSERT_STR("1.234,5", say("t.n", {{"n", 1234.5, 1}}));
    use("hi", ini);
    ASSERT_STR("12,34,567", say("t.n", {{"n", 1234567}}));
    use("not a language", ini);  // a user's file may be called anything
    ASSERT_STR("1,234.5", say("t.n", {{"n", 1234.5, 1}}));
}

static void test_missing_entry_is_english() {
    use("de", "[tray]\nquit = R-TP0 beenden\n");
    ASSERT_STR("R-TP0 beenden", say("tray.quit"));
    ASSERT_STR("Settings", say("tray.settings"));
}

static void test_broken_file_is_not_used() {
    std::string why;
    TEST_ASSERT_FALSE(use("de", "[tray]\nquit = Beenden\nno equals sign\n", why));
    TEST_ASSERT_TRUE_MESSAGE(why.rfind("can't read line 3 of ", 0) == 0, why.c_str());
    ASSERT_STR("Quit R-TP0", say("tray.quit"));
}

static void test_missing_file() {
    std::string why;
    TEST_ASSERT_TRUE(lang::set_language("en", L"Z:\\nope\\en.ini", why));
    TEST_ASSERT_FALSE(lang::set_language("xx", L"Z:\\nope\\xx.ini", why));
    ASSERT_STR("no texts for the language xx", why);
    ASSERT_STR("Quit R-TP0", say("tray.quit"));
}

// "long": every entry is 40 % longer, its values aren't.
static void test_long() {
    std::string why;
    TEST_ASSERT_TRUE(lang::set_language("long", L"", why));
    ASSERT_STR("Quit R-TP0 lon", say("tray.quit"));
    use("long", "[t]\na = {name}!!!!\n");
    ASSERT_STR("x!!!! lon", say("t.a", {{"name", L"x"}}));
    use_english();
    ASSERT_STR("Quit R-TP0", say("tray.quit"));
}

RTY_TESTS(RUN_TEST(test_english_from_the_start); RUN_TEST(test_builtin_files_are_valid);
          RUN_TEST(test_unknown_id_shows_itself); RUN_TEST(test_values_in_any_order); RUN_TEST(test_text_as_a_value);
          RUN_TEST(test_english_plurals); RUN_TEST(test_plurals_of_other_languages); RUN_TEST(test_numbers);
          RUN_TEST(test_missing_entry_is_english); RUN_TEST(test_broken_file_is_not_used); RUN_TEST(test_missing_file);
          RUN_TEST(test_long);)
