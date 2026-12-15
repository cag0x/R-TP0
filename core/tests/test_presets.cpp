// Unit test for themes and subtitle styles as INI files (issue #80).
#include "rty/core/presets.h"
#include <windows.h>
#include <filesystem>
#include <fstream>
#include "rty_test.h"

using namespace rty::presets;
static rty::logging::Logger log_() { return rty::logging::Logger("test"); }
static std::string get(const Preset& p, const char* s, const char* k) {
    std::string v;
    return p.ini.get(s, k, v) ? v : "<missing>";
}

static void test_read_needs_a_name() {
    Preset p;
    std::string why;
    TEST_ASSERT_FALSE(read("[theme]\ndark=true\n", "x", "theme", p, why));
    ASSERT_STR("no name in [theme]", why);
    TEST_ASSERT_TRUE(read("[theme]\nname=Ocean\n", "ocean", "theme", p, why));
    ASSERT_STR("Ocean", p.name);
    ASSERT_STR("ocean", p.id);
}
static void test_builtins_have_every_token() {
    for (auto& t : builtin_themes())
        for (auto* k :
             {"bg", "surface", "surface-2", "text", "muted", "accent", "accent-text", "focus", "selected", "radius"})
            TEST_ASSERT_NOT_EQUAL_MESSAGE(0, get(t, "window", k).compare("<missing>"), k);
    ASSERT_STR("<missing>", get(builtin_themes()[0], "window", "font"));  // not themeable
    TEST_ASSERT_EQUAL(3, (int)builtin_styles().size());
}
static void test_three_line_theme_fills_in_from_dark() {
    Preset p;
    std::string why;
    TEST_ASSERT_TRUE(read("[theme]\nname=Ocean\ndark=true\n[window]\naccent=#00aacc\n", "ocean", "theme", p, why));
    Preset full = resolved(p);
    ASSERT_STR("#00aacc", get(full, "window", "accent"));
    ASSERT_STR("#202020", get(full, "window", "bg"));  // from Dark
    ASSERT_STR("Ocean", full.name);
    ASSERT_STR("#000000C8", get(full, "subtitle", "background_color"));
}
static void test_style_round_trip_and_match() {
    rty::render::Style s;
    const Preset& outline = *find(builtin_styles(), "outline");
    TEST_ASSERT_FALSE(style_matches(outline.ini, "subtitle", s));
    std::vector<std::string> problems;
    apply_style(outline.ini, "subtitle", s, problems);
    TEST_ASSERT_EQUAL(0, (int)problems.size());
    TEST_ASSERT_TRUE(s.text_border);
    TEST_ASSERT_EQUAL(0, s.background_color.a);
    TEST_ASSERT_TRUE(style_matches(outline.ini, "subtitle", s));
    s.text_border_width = 5;  // a change by hand: no longer the style
    TEST_ASSERT_FALSE(style_matches(outline.ini, "subtitle", s));
    TEST_ASSERT_TRUE(style_matches(find(builtin_themes(), "light")->ini, "subtitle", rty::render::Style{}));
}
static void test_bad_values_and_missing_font() {
    rty::settings::Ini ini;
    std::string why;
    TEST_ASSERT_TRUE(ini.parse("[subtitle]\nfont=No Such Font 123\nfont_size=999\ntext_color=blue\n", why));
    rty::render::Style s;
    std::vector<std::string> problems;
    apply_style(ini, "subtitle", s, problems);
    TEST_ASSERT_EQUAL(3, (int)problems.size());
    TEST_ASSERT_TRUE(s.font == FALLBACK_FONT);
    TEST_ASSERT_EQUAL(28, s.font_size);  // unchanged
}
static void test_load_skips_bad_and_taken() {
    wchar_t tmp[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    auto dir = std::filesystem::path(tmp) / L"rty-test-presets";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    std::ofstream(dir / "Ocean.ini") << "[theme]\nname=Ocean\n";
    std::ofstream(dir / "broken.ini") << "[theme]\nno equals\n";
    std::ofstream(dir / "light.ini") << "[theme]\nname=Mine\n";
    std::ofstream(dir / "notes.txt") << "not a theme";
    std::vector<std::string> taken{"light", "dark"};
    auto all = load({dir.wstring(), L"no-such-dir"}, "theme", taken, log_());
    TEST_ASSERT_EQUAL(1, (int)all.size());
    ASSERT_STR("ocean", all[0].id);
    TEST_ASSERT_TRUE(find(all, "ocean") != nullptr);
}

RTY_TESTS(RUN_TEST(test_read_needs_a_name); RUN_TEST(test_builtins_have_every_token);
          RUN_TEST(test_three_line_theme_fills_in_from_dark); RUN_TEST(test_style_round_trip_and_match);
          RUN_TEST(test_bad_values_and_missing_font); RUN_TEST(test_load_skips_bad_and_taken);)
