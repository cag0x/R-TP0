#pragma once
#include <string>
#include "plugins/plugin_api.h"

namespace rty::plugins {

// Checks a value typed or sent for a field. On success `out` is its normal form (ints without leading zeros or
// '+', colors as #RRGGBBAA); on failure `why` says what's wrong.
bool check_value(const Field& field, const std::string& value, std::string& out, std::string& why);

// Checks a whole page as registered: keys unique and non-empty, defaults valid, Int min <= max, Choice non-empty.
bool check_page(const SettingsPage& page, std::string& why);

}  // namespace rty::plugins
