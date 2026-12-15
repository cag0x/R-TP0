/// @file
/// Implementation of rty/app/tray_status.h.
/// @ingroup app
#include "rty/app/tray_status.h"
#include "rty/core/lang.h"

namespace rty::app {

static std::wstring s_update;  ///< set_update_available()'s version

TrayStatus tray_status(bool listening, const Warning* problem, const std::wstring& update_version) {
    TrayStatus s;
    s.tip = lang::text(listening ? "tray.tip_listening" : "tray.tip_off");
    if (!update_version.empty()) {
        s.badge = Badge::Update;
        s.tip = lang::text("tray.tip_update", {{"version", update_version}});
        s.update = lang::text("tray.update", {{"version", update_version}});
    }
    if (problem) {  // a problem outranks an update; both lines show, the problem first
        s.badge = is_error(problem->id) ? Badge::Error : Badge::Warning;
        s.tip = lang::text("tray.tip_problem", {{"problem", problem->title}});
        s.problem = lang::text("tray.problem", {{"problem", problem->title}});
    }
    if (s.tip.size() > 127) s.tip = s.tip.substr(0, 126) + L"…";  // NOTIFYICONDATA's szTip holds 128
    return s;
}

void set_update_available(const std::wstring& version) { s_update = version; }

const std::wstring& update_available() { return s_update; }

}  // namespace rty::app
