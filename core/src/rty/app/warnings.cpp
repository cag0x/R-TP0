/// @file
/// Implementation of rty/app/warnings.h.
/// @ingroup app
#include "rty/app/warnings.h"
#include <algorithm>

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

void set_warning(Warning w) {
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

void on_warnings(std::function<void()> listener) { s_listeners.push_back(std::move(listener)); }

}  // namespace rty::app
