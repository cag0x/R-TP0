#pragma once
/// @file
/// What the tray icon says (greta's #54 "Status on the tray icon"): one badge at a time, error > warning > update,
/// its tooltip and the menu's top line. The badge stays until its cause is fixed: closing Home's bar doesn't clear
/// it. Main thread only.
/// @ingroup app
#include <string>
#include "rty/app/warnings.h"

namespace rty::app {

/// @addtogroup app
/// @{

/// The tray icon's badge.
enum class Badge {
    None,     ///< the plain logo
    Update,   ///< a new version is out (#115)
    Warning,  ///< something to fix; R-TP0 still listens
    Error,    ///< R-TP0 can't listen (no sound device, the model didn't load)
};

/// The tray icon's state as it should show now.
struct TrayStatus {
    Badge badge = Badge::None;  ///< its badge
    std::wstring tip;           ///< its tooltip, under 128 characters ("R-TP0: listening")
    std::wstring problem;       ///< the menu's top line for the problem ("Couldn't start listening…"), or ""
    std::wstring update;        ///< the menu's line for an update ("Update to 0.2.0…"), or ""
};

/// Works out the tray's state.
/// @param listening Whether R-TP0 listens.
/// @param problem The newest warning not fixed (closed on Home or not), or nullptr.
/// @param update_version A new version that's out ("0.2.0"), or "".
/// @return The state.
TrayStatus tray_status(bool listening, const Warning* problem, const std::wstring& update_version);

/// Tells the tray a new version is out (#115 calls it), or that there's none ("").
/// @param version The version, as "0.2.0".
void set_update_available(const std::wstring& version);
/// The version set_update_available() gave.
/// @return It, or "".
const std::wstring& update_available();

/// @}

}  // namespace rty::app
