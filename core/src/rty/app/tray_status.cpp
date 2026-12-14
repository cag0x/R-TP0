/// @file
/// Implementation of rty/app/tray_status.h.
/// @ingroup app
#include "rty/app/tray_status.h"

namespace rty::app {

static std::wstring s_update;  ///< set_update_available()'s version

TrayStatus tray_status(bool listening, const Warning* problem, const std::wstring& update_version) {
    TrayStatus s;
    s.tip = listening ? L"R-TP0: listening" : L"R-TP0: off";
    if (!update_version.empty()) {
        s.badge = Badge::Update;
        s.tip = L"R-TP0: version " + update_version + L" is out";
        s.update = L"Update to " + update_version + L"…";
    }
    if (problem) {  // a problem outranks an update; both lines show, the problem first
        s.badge = is_error(problem->id) ? Badge::Error : Badge::Warning;
        s.tip = L"R-TP0: " + problem->title;
        s.problem = problem->title + L"…";
    }
    if (s.tip.size() > 127) s.tip = s.tip.substr(0, 126) + L"…";  // NOTIFYICONDATA's szTip holds 128
    return s;
}

void set_update_available(const std::wstring& version) { s_update = version; }

const std::wstring& update_available() { return s_update; }

}  // namespace rty::app
