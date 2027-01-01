#pragma once
/// @file
/// The plugins' commands (#281): `plugins`, `plugin-info`, `plugin-test`, `models`, `outputs` and `translation`, and
/// two helpers the app's other code shares with them.
#include <string>
#include <vector>
#include "rty/app/commands.h"
#include "rty/models/engine.h"
#include "rty/outputs/router.h"
#include "rty/pipeline/translation.h"
#include "rty/plugins/loader.h"

namespace rty::app {

/// @addtogroup app
/// @{

/// A plugin's object, by its name.
/// @tparam T Engine or Output.
/// @param all The instances.
/// @param name The plugin's name.
/// @return Its object, or nullptr.
template <class T>
T* instance(std::vector<plugins::Instance<T>>& all, const std::string& name) {
    for (auto& i : all)
        if (i.host->name() == name) return i.object.get();
    return nullptr;
}

/// Every plugin found, a line each: loaded ones with their kind and version, rejected ones with the reason.
/// @param plugins The loader.
/// @return The lines.
std::vector<std::string> plugin_lines(const plugins::Loader& plugins);

/// Registers the plugins' commands. They take main's own variables by reference: those are set by the time
/// Stage::Plugins is reached, which the commands need, and read only when a command runs.
/// @param dispatcher Where.
/// @param loader The loaded plugins.
/// @param engines One instance of each engine plugin.
/// @param translators One instance of each translator plugin.
/// @param model_dirs Where models are looked for, in order.
/// @param router The outputs.
/// @param translation The translation stage.
void register_plugin_commands(commands::Dispatcher& dispatcher, plugins::Loader* const& loader,
                              std::vector<plugins::Instance<models::Engine>>& engines,
                              std::vector<plugins::Instance<models::Translator>>& translators,
                              const std::vector<std::wstring>& model_dirs, outputs::Router* const& router,
                              pipeline::Translation* const& translation);

/// @}

}  // namespace rty::app
