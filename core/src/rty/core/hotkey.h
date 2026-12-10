#pragma once
/// @file
/// Global shortcuts: their text form ("Ctrl+Alt+U") and what RegisterHotKey takes.
#include <windows.h>
#include <string>

namespace rty::hotkey {

/// @addtogroup core_system
/// @{

/// A global shortcut as RegisterHotKey takes it. Written like "Ctrl+Alt+U"; "" is none.
struct Combo {
    UINT mods = 0;  ///< MOD_CONTROL | MOD_ALT | MOD_SHIFT | MOD_WIN
    UINT vk = 0;    ///< 0: none
};

/// Keys: A-Z, 0-9, F1-F24, Num0-Num9, Space, Insert, Delete, Home, End, PageUp, PageDown, Up, Down, Left, Right,
/// Pause. Needs Ctrl, Alt or Win unless the key is F1-F24 (Shift alone would take a typed letter from every app).
/// @param text The shortcut's text, e.g. "Ctrl+Alt+U"; "" is none.
/// @param out Gets the shortcut.
/// @param why What's wrong with the text, when it can't be parsed.
/// @return True if it parsed.
bool parse(const std::string& text, Combo& out, std::string& why);
/// A shortcut's text form, as parse() reads it.
/// @param c The shortcut.
/// @return Its text; "" for none, or if the key has no name in parse()'s list.
std::string format(const Combo& c);

/// @}

}  // namespace rty::hotkey
