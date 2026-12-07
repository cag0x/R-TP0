#pragma once
#include <windows.h>
#include <string>

namespace rty::hotkey {

// A global shortcut as RegisterHotKey takes it. Written like "Ctrl+Alt+U"; "" is none.
struct Combo {
    UINT mods = 0;  // MOD_CONTROL | MOD_ALT | MOD_SHIFT | MOD_WIN
    UINT vk = 0;    // 0: none
};

// Keys: A-Z, 0-9, F1-F24, Num0-Num9, Space, Insert, Delete, Home, End, PageUp, PageDown, Up, Down, Left, Right,
// Pause. Needs Ctrl, Alt or Win unless the key is F1-F24 (Shift alone would take a typed letter from every app).
bool parse(const std::string& text, Combo& out, std::string& why);
std::string format(const Combo& c);  // "" if the key has no name above

}  // namespace rty::hotkey
