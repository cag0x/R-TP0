// Unit test for shortcut names.
#include "core/hotkey.h"
#include <cstdio>

using namespace rty::hotkey;
static int g_fail = 0;
static void check(const char* name, bool ok) {
    std::printf("%s: %s\n", ok ? "pass" : "FAIL", name);
    if (!ok) g_fail = 1;
}
static std::string round(const char* text) {
    Combo c;
    std::string why;
    return parse(text, c, why) ? format(c) : "err " + why;
}

int main() {
    Combo c;
    std::string why;
    check("Ctrl+Alt+U", parse("Ctrl+Alt+U", c, why) && c.mods == (MOD_CONTROL | MOD_ALT) && c.vk == 'U');
    check("normal form: case and order", round("shift+ctrl+u") == "Ctrl+Shift+U");
    check("F keys, Num keys, named keys", round("Alt+F12") == "Alt+F12" && round("Ctrl+Num5") == "Ctrl+Num5" &&
                                              round("Win+PageDown") == "Win+PageDown");
    check("an F key alone is fine", round("F9") == "F9");
    check("empty is none", parse("", c, why) && c.vk == 0 && format(c).empty());
    check("needs a modifier", round("U") == "err needs Ctrl, Alt or Win" && round("Shift+U") == "err needs Ctrl, Alt or Win");
    check("unknown key", round("Ctrl+Nope") == "err unknown key \"nope\"");
    check("unknown modifier", round("Hyper+U") == "err \"hyper\" isn't Ctrl, Alt, Shift or Win");
    check("no key", round("Ctrl+") == "err unknown key \"\"");
    check("unnamed key formats empty", format(Combo{MOD_CONTROL, VK_OEM_1}).empty());
    return g_fail;
}
