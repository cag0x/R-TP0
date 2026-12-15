#pragma once
/// @file
/// Checking plugins' settings fields and pages, and keeping their values in settings.ini.
#include <string>
#include <vector>
#include "rty/core/settings.h"
#include "rty/plugins/plugin_api.h"

namespace rty::plugins {

/// @addtogroup host
/// @{

/// Checks a value typed or sent for a field.
/// @param field The field.
/// @param value The value.
/// @param out Its normal form, on success: ints without leading zeros or '+', colors as `#RRGGBBAA`.
/// @param why What's wrong, on failure.
/// @return True if it's valid.
bool check_value(const Field& field, const std::string& value, std::string& out, std::string& why);

/// Checks a whole page as registered: keys unique and non-empty, defaults valid, Int min <= max (and its choices
/// whole numbers in range), Choice non-empty, choice_labels one per choice, depends_on a Bool field above.
/// @param page The page.
/// @param why What's wrong, on failure.
/// @return True if it's valid.
bool check_page(const SettingsPage& page, std::string& why);

/// The page as the user left it: saved values in `section` replace the defaults (an invalid one is logged and
/// skipped), and every change is saved.
/// @param page The page as registered.
/// @param store The settings file.
/// @param section Its section for this page.
/// @param log Where an invalid saved value is reported.
/// @param skip Keys that aren't kept.
/// @return The page, with saved values and an on_change that saves.
SettingsPage persisted(const SettingsPage& page, settings::Store& store, const std::string& section,
                       const logging::Logger& log, std::vector<std::string> skip = {});

/// @}

}  // namespace rty::plugins
