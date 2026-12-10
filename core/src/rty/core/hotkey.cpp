/// @file
/// Implementation of rty/core/hotkey.h.
/// @ingroup core_system
#include "rty/core/hotkey.h"
#include <cctype>

namespace rty::hotkey {

/// The name of a key in a shortcut's text form, e.g. "F5", "PageUp".
/// @param vk The key's virtual-key code.
/// @return Its name, or "" for a key without one.
static std::string key_name(UINT vk) {
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) return std::string(1, (char)vk);
    if (vk >= VK_F1 && vk <= VK_F24) return "F" + std::to_string(vk - VK_F1 + 1);
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) return "Num" + std::to_string(vk - VK_NUMPAD0);
    struct Named {
        UINT vk;
        const char* name;
    };
    static const Named names[] = {{VK_SPACE, "Space"},   {VK_INSERT, "Insert"}, {VK_DELETE, "Delete"},
                                  {VK_HOME, "Home"},     {VK_END, "End"},       {VK_PRIOR, "PageUp"},
                                  {VK_NEXT, "PageDown"}, {VK_UP, "Up"},         {VK_DOWN, "Down"},
                                  {VK_LEFT, "Left"},     {VK_RIGHT, "Right"},   {VK_PAUSE, "Pause"}};
    for (auto& n : names)
        if (n.vk == vk) return n.name;
    return "";
}

/// ASCII lower case.
/// @param s The text.
/// @return It in lower case.
static std::string lower(std::string s) {
    for (auto& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

bool parse(const std::string& text, Combo& out, std::string& why) {
    out = Combo();
    if (text.empty()) return true;
    size_t start = 0;
    while (true) {
        size_t plus = text.find('+', start);
        std::string part = lower(text.substr(start, plus == std::string::npos ? std::string::npos : plus - start));
        bool last = plus == std::string::npos;
        if (!last) {
            if (part == "ctrl")
                out.mods |= MOD_CONTROL;
            else if (part == "alt")
                out.mods |= MOD_ALT;
            else if (part == "shift")
                out.mods |= MOD_SHIFT;
            else if (part == "win")
                out.mods |= MOD_WIN;
            else
                return why = "\"" + part + "\" isn't Ctrl, Alt, Shift or Win", false;
            start = plus + 1;
            continue;
        }
        for (UINT vk = 1; vk < 256 && !out.vk; ++vk)
            if (!part.empty() && lower(key_name(vk)) == part) out.vk = vk;
        if (!out.vk) return why = "unknown key \"" + part + "\"", false;
        break;
    }
    bool function_key = out.vk >= VK_F1 && out.vk <= VK_F24;
    if (!(out.mods & (MOD_CONTROL | MOD_ALT | MOD_WIN)) && !function_key) return why = "needs Ctrl, Alt or Win", false;
    return true;
}

std::string format(const Combo& c) {
    if (!c.vk) return "";
    std::string name = key_name(c.vk);
    if (name.empty()) return "";
    std::string out;
    if (c.mods & MOD_CONTROL) out += "Ctrl+";
    if (c.mods & MOD_ALT) out += "Alt+";
    if (c.mods & MOD_SHIFT) out += "Shift+";
    if (c.mods & MOD_WIN) out += "Win+";
    return out + name;
}

}  // namespace rty::hotkey
