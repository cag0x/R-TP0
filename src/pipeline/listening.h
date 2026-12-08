#pragma once
#include <functional>
#include "core/cfar.h"
#include "plugins/plugin_api.h"

namespace rty::pipeline {

// The Listening page: the speech detector's settings, in the app and in rty-bench. on_config gets the whole
// config after every change.
plugins::SettingsPage listening_page(std::function<void(const audio::CfarConfig&)> on_config);

}  // namespace rty::pipeline
