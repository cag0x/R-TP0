#pragma once
/// @file
/// The Listening settings page: the speech detector's settings.
#include <functional>
#include "rty/core/cfar.h"
#include "rty/plugins/plugin_api.h"

namespace rty::pipeline {

/// @addtogroup host
/// @{

/// The Listening page: the speech detector's settings, in the app and in r-tp0-bench. on_config gets the whole
/// config after every change.
/// @param on_config Gets the detector's whole config after every change, on the UI thread.
/// @param voice_model The voice model's plugin is loaded: "Find speech by" offers it, as the default.
/// @return The page, ready to register.
plugins::SettingsPage listening_page(std::function<void(const audio::CfarConfig&)> on_config, bool voice_model = false);

/// @}

}  // namespace rty::pipeline
