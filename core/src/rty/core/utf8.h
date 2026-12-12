#pragma once
/// @file
/// UTF-8 to UTF-16 and back, for Windows' wide-character API. Header-only, so plugins have it too.
#include <windows.h>
#include <string>

namespace rty {

/// @addtogroup core_text
/// @{

/// UTF-8 to UTF-16.
/// @param s UTF-8 text.
/// @return The same text in UTF-16.
inline std::wstring widen(const std::string& s) {
    std::wstring w(MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), (int)w.size());
    return w;
}

/// UTF-16 to UTF-8.
/// @param w UTF-16 text.
/// @return The same text in UTF-8.
inline std::string narrow(const std::wstring& w) {
    std::string s(WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), s.data(), (int)s.size(), nullptr, nullptr);
    return s;
}

/// @}

}  // namespace rty
