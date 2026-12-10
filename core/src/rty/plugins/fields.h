#pragma once
#include <string>
#include <vector>
#include "rty/core/settings.h"
#include "rty/plugins/plugin_api.h"

namespace rty::plugins {

// Checks a value typed or sent for a field. On success `out` is its normal form (ints without leading zeros or
// '+', colors as #RRGGBBAA); on failure `why` says what's wrong.
bool check_value(const Field& field, const std::string& value, std::string& out, std::string& why);

// Checks a whole page as registered: keys unique and non-empty, defaults valid, Int min <= max, Choice non-empty.
bool check_page(const SettingsPage& page, std::string& why);

// The page as the user left it: saved values in `section` replace the defaults (an invalid one is logged and
// skipped), and every change is saved. Keys in `skip` aren't kept.
SettingsPage persisted(const SettingsPage& page, settings::Store& store, const std::string& section,
                       const logging::Logger& log, std::vector<std::string> skip = {});

}  // namespace rty::plugins
