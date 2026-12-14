/// @file
/// Implementation of rty/app/warnings.h.
/// @ingroup app
#include "rty/app/warnings.h"
#include <algorithm>
#include <cstdlib>
#include <cwctype>

namespace rty::app {

/// A warning and whether the user closed it.
struct Held {
    Warning warning;         ///< the warning
    bool dismissed = false;  ///< closed with ✕: hidden until it happens again
};
static std::vector<Held> s_warnings;                    ///< oldest first
static std::vector<std::function<void()>> s_listeners;  ///< told of every change

/// Tells every listener.
static void changed() {
    for (auto& l : s_listeners) l();
}

/// Removes a warning by its id.
/// @param id Its id.
/// @return True if there was one.
static bool remove(const std::string& id) {
    auto it = std::remove_if(s_warnings.begin(), s_warnings.end(), [&](const Held& h) { return h.warning.id == id; });
    bool any = it != s_warnings.end();
    s_warnings.erase(it, s_warnings.end());
    return any;
}

std::wstring without_profile(std::wstring text) {
    for (const wchar_t* name : {L"LOCALAPPDATA", L"USERPROFILE"}) {  // the longer one first: it's inside the other
        const wchar_t* value = _wgetenv(name);
        std::wstring dir = value ? value : L"";
        while (!dir.empty() && (dir.back() == L'\\' || dir.back() == L'/')) dir.pop_back();
        if (dir.size() < 3) continue;          // unset, or a drive's root
        std::wstring lower = text, key = dir;  // compared in lower case, with / as \ (C:/Users/Ann too)
        for (auto* s : {&lower, &key})
            std::transform(s->begin(), s->end(), s->begin(),
                           [](wchar_t c) { return c == L'/' ? L'\\' : (wchar_t)towlower(c); });
        for (size_t at = lower.find(key); at != std::wstring::npos; at = lower.find(key, at + 1)) {
            size_t end = at + key.size();
            if (end < lower.size() && lower[end] != L'\\') continue;  // C:\Users\Ann2: not Ann's
            std::wstring with = L"%" + std::wstring(name) + L"%";
            text.replace(at, key.size(), with);
            lower.replace(at, key.size(), with);
        }
    }
    return text;
}

void set_warning(Warning w) {
    w.details = without_profile(w.details);  // Details, and #117's report, never name the account
    remove(w.id);
    s_warnings.push_back({std::move(w)});
    changed();
}

void clear_warning(const std::string& id) {
    if (remove(id)) changed();
}

void dismiss_warning(const std::string& id) {
    for (auto& h : s_warnings)
        if (h.warning.id == id && !h.dismissed) {
            h.dismissed = true;
            changed();
        }
}

const Warning* current_warning() {
    for (auto it = s_warnings.rbegin(); it != s_warnings.rend(); ++it)
        if (!it->dismissed) return &it->warning;
    return nullptr;
}

bool is_error(const std::string& id) { return id == "listen" || id == "model"; }

const Warning* newest_warning() { return s_warnings.empty() ? nullptr : &s_warnings.back().warning; }

void on_warnings(std::function<void()> listener) { s_listeners.push_back(std::move(listener)); }

}  // namespace rty::app
