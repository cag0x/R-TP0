// Unit test for plugin settings field checks.
#include "rty/plugins/fields.h"
#include "rty_test.h"

using namespace rty::plugins;

static std::string norm(const Field& f, const std::string& v) {
    std::string out, why;
    return check_value(f, v, out, why) ? out : "REJECTED " + why;
}
static bool rejected(const Field& f, const std::string& v) { return norm(f, v).rfind("REJECTED", 0) == 0; }

static const Field INTERVAL{"interval", "Interval", Field::Type::Int, "2000", 500, 60000};
static const Field SOUND{"sound", "Sound", Field::Type::Bool, "false"};
static const Field MOOD{"mood", "Mood", Field::Type::Choice, "calm", 0, 0, {"calm", "happy"}};
static const Field TINT{"tint", "Tint", Field::Type::Color, "#FFFFFFFF"};
static const Field HOST{"host", "Host", Field::Type::Text, "127.0.0.1"};
static const Field KEY{"key", "Key", Field::Type::Hotkey, "Ctrl+Alt+U"};

static void test_int_in_range() { ASSERT_STR("1500", norm(INTERVAL, "1500")); }
static void test_int_bounds_inclusive() {
    ASSERT_STR("500", norm(INTERVAL, "500"));
    ASSERT_STR("60000", norm(INTERVAL, "60000"));
}
static void test_int_out_of_range() {
    ASSERT_STR("REJECTED must be a whole number from 500 to 60000", norm(INTERVAL, "499"));
}
static void test_int_leading_zeros() { ASSERT_STR("1500", norm(INTERVAL, "01500")); }
static void test_bad_ints_rejected() {
    for (const char* bad : {"", "-", "+5", "1.5", "1e3", " 600", "600 ", "abc", "99999999999999999999"})
        TEST_ASSERT_TRUE_MESSAGE(rejected(INTERVAL, bad), bad);
}
static void test_negative_ints() {
    Field neg{"offset", "Offset", Field::Type::Int, "0", -10, 10};
    ASSERT_STR("-10", norm(neg, "-10"));
    TEST_ASSERT_TRUE(rejected(neg, "-11"));
}
static void test_bool_field() {
    ASSERT_STR("true", norm(SOUND, "true"));
    ASSERT_STR("REJECTED must be true or false", norm(SOUND, "1"));
}
static void test_choice_field() {
    ASSERT_STR("happy", norm(MOOD, "happy"));
    ASSERT_STR("REJECTED must be one of: calm happy", norm(MOOD, "Happy"));
}
static void test_color_normalized() {
    ASSERT_STR("#FF8000FF", norm(TINT, "#ff8000"));
    TEST_ASSERT_TRUE(rejected(TINT, "red"));
}
static void test_text_field() {
    ASSERT_STR("", norm(HOST, ""));
    ASSERT_STR("REJECTED must be one line", norm(HOST, "a\nb"));
}
static void test_hotkey_normalized() {
    ASSERT_STR("Ctrl+Alt+U", norm(KEY, "alt+ctrl+u"));
    ASSERT_STR("", norm(KEY, ""));
    ASSERT_STR("REJECTED needs Ctrl, Alt or Win", norm(KEY, "U"));
}

static SettingsPage page() {
    return {"Echo", {INTERVAL, SOUND, MOOD, TINT, HOST, KEY}, [](const std::string&, const std::string&) {}};
}
static void test_good_page() {
    std::string why;
    TEST_ASSERT_TRUE_MESSAGE(check_page(page(), why), why.c_str());
}
static void test_duplicate_key() {
    auto p = page();
    p.fields.push_back(INTERVAL);
    std::string why;
    TEST_ASSERT_FALSE(check_page(p, why));
    ASSERT_STR("two fields have the key interval", why);
}
// #215: a key settings.ini can't keep (it would come back as another key, a comment or a section) is refused.
static void test_key_settings_ini_can_keep() {
    for (const char* key : {"a=b", "a:b", "#k", ";k", "[k]", "k\n[other]\nx", " k"}) {
        auto p = page();
        p.fields[0].key = key;
        std::string why;
        TEST_ASSERT_FALSE_MESSAGE(check_page(p, why), key);
    }
    auto p = page();
    p.fields[0].key = "model.size-2_b";
    std::string why;
    TEST_ASSERT_TRUE_MESSAGE(check_page(p, why), why.c_str());
}
static void test_bad_default() {
    auto p = page();
    p.fields[0].default_value = "10";
    std::string why;
    TEST_ASSERT_FALSE(check_page(p, why));
    ASSERT_STR("interval: default must be a whole number from 500 to 60000", why);
}
static void test_choice_without_choices() {
    auto p = page();
    p.fields[2].choices.clear();
    std::string why;
    TEST_ASSERT_FALSE(check_page(p, why));
}
static void test_no_on_change() {
    auto p = page();
    p.on_change = nullptr;
    std::string why;
    TEST_ASSERT_FALSE(check_page(p, why));
}

static Field steps() {  // an Int shown as named steps
    Field f{"wait", "Wait", Field::Type::Int, "1500", 1000, 5000, {"1000", "1500", "5000"}};
    f.choice_labels = {"1 second", "1.5 seconds", "5 seconds"};
    return f;
}
static void test_int_steps_only_their_values() {
    ASSERT_STR("1500", norm(steps(), "01500"));
    ASSERT_STR("REJECTED must be one of: 1000 1500 5000", norm(steps(), "2000"));
}
static void test_int_steps_page() {
    auto p = page();
    p.fields.push_back(steps());
    std::string why;
    TEST_ASSERT_TRUE_MESSAGE(check_page(p, why), why.c_str());
    p.fields.back().choices[1] = "01500";
    TEST_ASSERT_FALSE(check_page(p, why));
    ASSERT_STR("wait: choice 01500 must be written as 1500", why);
    p.fields.back().choices[1] = "9000";
    TEST_ASSERT_FALSE(check_page(p, why));
    ASSERT_STR("wait: choice 9000 must be a whole number from 1000 to 5000", why);
}
static void test_choice_labels_one_per_choice() {
    auto p = page();
    p.fields[2].choice_labels = {"Calm"};
    std::string why;
    TEST_ASSERT_FALSE(check_page(p, why));
    ASSERT_STR("mood: choice_labels must match choices one to one", why);
}
static void test_depends_on() {
    auto p = page();
    p.fields[4].depends_on = "sound";  // host under the sound Bool, which is above it: fine
    std::string why;
    TEST_ASSERT_TRUE_MESSAGE(check_page(p, why), why.c_str());
    p.fields[4].depends_on = "mood";  // not a Bool
    TEST_ASSERT_FALSE(check_page(p, why));
    ASSERT_STR("host: depends_on must name a Bool field above it", why);
    p.fields[4].depends_on = "";
    p.fields[0].depends_on = "sound";  // below it
    TEST_ASSERT_FALSE(check_page(p, why));
    p.fields[0].depends_on = "nothing";
    TEST_ASSERT_FALSE(check_page(p, why));
}
// #217: the page builds groups in the order they first come, normal ones before advanced ones; a Bool built after the
// field would leave it not nested and always shown.
static void test_nested_only_under_a_bool_built_first() {
    Field p{"p", "P", Field::Type::Text, ""}, a{"a", "A", Field::Type::Bool, "false"},
        c{"c", "C", Field::Type::Text, ""};
    p.group = c.group = "Y", a.group = "X", c.depends_on = "a";
    SettingsPage page{"Echo", {p, a, c}, [](const std::string&, const std::string&) {}};
    std::string why;
    TEST_ASSERT_FALSE(check_page(page, why));  // group Y comes first, with C in it, before A's group X
    ASSERT_STR("c: depends_on must name a Bool the page shows before it", why);
    page.fields[0].group = "X";  // now X comes first: A is built before C
    TEST_ASSERT_TRUE_MESSAGE(check_page(page, why), why.c_str());
    page.fields[1].advanced = true;  // A advanced, C not: C is built first
    TEST_ASSERT_FALSE(check_page(page, why));
    page.fields[2].advanced = true;  // both advanced, X first again
    TEST_ASSERT_TRUE_MESSAGE(check_page(page, why), why.c_str());
    page.fields[1].advanced = false;  // A normal, C advanced: normal rows come first (the echo test plugin's case)
    TEST_ASSERT_TRUE_MESSAGE(check_page(page, why), why.c_str());
    page.fields[1].primary = true;  // A on Home: not on the page at all
    TEST_ASSERT_FALSE(check_page(page, why));
}
static void test_folder_and_file() {
    Field folder{"folder", "Folder", Field::Type::Folder, "C:\\Users"}, file{"t", "Template", Field::Type::File, ""};
    ASSERT_STR("D:\\x", norm(folder, "D:\\x"));
    ASSERT_STR("", norm(file, ""));
    TEST_ASSERT_TRUE(rejected(file, "a\nb"));
}

RTY_TESTS(RUN_TEST(test_int_in_range); RUN_TEST(test_int_bounds_inclusive); RUN_TEST(test_int_out_of_range);
          RUN_TEST(test_int_leading_zeros); RUN_TEST(test_bad_ints_rejected); RUN_TEST(test_negative_ints);
          RUN_TEST(test_bool_field); RUN_TEST(test_choice_field); RUN_TEST(test_color_normalized);
          RUN_TEST(test_text_field); RUN_TEST(test_hotkey_normalized); RUN_TEST(test_good_page);
          RUN_TEST(test_duplicate_key); RUN_TEST(test_key_settings_ini_can_keep); RUN_TEST(test_bad_default);
          RUN_TEST(test_choice_without_choices); RUN_TEST(test_no_on_change);
          RUN_TEST(test_int_steps_only_their_values); RUN_TEST(test_int_steps_page);
          RUN_TEST(test_choice_labels_one_per_choice); RUN_TEST(test_depends_on);
          RUN_TEST(test_nested_only_under_a_bool_built_first); RUN_TEST(test_folder_and_file);)
