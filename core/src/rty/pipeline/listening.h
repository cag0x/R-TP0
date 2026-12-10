#pragma once
#include <functional>
#include "rty/core/cfar.h"
#include "rty/plugins/plugin_api.h"

namespace rty::pipeline {

// The Listening page: the speech detector's settings, in the app and in r-tp0-bench. on_config gets the whole
// config after every change.
plugins::SettingsPage listening_page(std::function<void(const audio::CfarConfig&)> on_config);

}  // namespace rty::pipeline
