// Unit test for plugin settings field checks.
#include "plugins/fields.h"
#include <cstdio>

using namespace rty::plugins;
static int g_fail = 0;

static void check(const char* name, bool ok) {
    std::printf("%s: %s\n", ok ? "pass" : "FAIL", name);
    if (!ok) g_fail = 1;
}

static std::string norm(const Field& f, const std::string& v) {
    std::string out, why;
    return check_value(f, v, out, why) ? out : "REJECTED " + why;
}

int main() {
    Field i{"interval", "Interval", Field::Type::Int, "2000", 500, 60000};
    check("int in range", norm(i, "1500") == "1500");
    check("int bounds inclusive", norm(i, "500") == "500" && norm(i, "60000") == "60000");
    check("int out of range", norm(i, "499") == "REJECTED must be a whole number from 500 to 60000");
    check("int leading zeros normalized", norm(i, "01500") == "1500");
    bool bad_ints = true;
    for (const char* bad : {"", "-", "+5", "1.5", "1e3", " 600", "600 ", "abc", "99999999999999999999"})
        bad_ints = bad_ints && norm(i, bad).rfind("REJECTED", 0) == 0;
    check("bad ints rejected", bad_ints);
    Field neg{"offset", "Offset", Field::Type::Int, "0", -10, 10};
    check("negative ints", norm(neg, "-10") == "-10" && norm(neg, "-11").rfind("REJECTED", 0) == 0);

    Field b{"sound", "Sound", Field::Type::Bool, "false"};
    check("bool", norm(b, "true") == "true" && norm(b, "1") == "REJECTED must be true or false");
    Field c{"mood", "Mood", Field::Type::Choice, "calm", 0, 0, {"calm", "happy"}};
    check("choice", norm(c, "happy") == "happy" && norm(c, "Happy") == "REJECTED must be one of: calm happy");
    Field col{"tint", "Tint", Field::Type::Color, "#FFFFFFFF"};
    check("color normalized", norm(col, "#ff8000") == "#FF8000FF" && norm(col, "red").rfind("REJECTED", 0) == 0);
    Field t{"host", "Host", Field::Type::Text, "127.0.0.1"};
    check("text", norm(t, "") == "" && norm(t, "a\nb") == "REJECTED must be one line");

    Field hk{"key", "Key", Field::Type::Hotkey, "Ctrl+Alt+U"};
    check("hotkey normalized", norm(hk, "alt+ctrl+u") == "Ctrl+Alt+U" && norm(hk, "") == "" &&
                                   norm(hk, "U") == "REJECTED needs Ctrl, Alt or Win");

    SettingsPage page{"Echo", {i, b, c, col, t, hk}, [](const std::string&, const std::string&) {}};
    std::string why;
    check("good page", check_page(page, why));
    SettingsPage dup = page;
    dup.fields.push_back(i);
    check("duplicate key", !check_page(dup, why) && why == "two fields have the key interval");
    SettingsPage bad_default = page;
    bad_default.fields[0].default_value = "10";
    check("bad default", !check_page(bad_default, why) &&
                             why == "interval: default must be a whole number from 500 to 60000");
    SettingsPage no_choices = page;
    no_choices.fields[2].choices.clear();
    check("choice without choices", !check_page(no_choices, why));
    SettingsPage no_cb = page;
    no_cb.on_change = nullptr;
    check("no on_change", !check_page(no_cb, why));
    return g_fail;
}
