#pragma once
/// @file
/// The engines' speech models: what each needs (download size, graphics memory) and whether it is on disk.
#include <string>
#include <vector>
#include "rty/plugins/loader.h"

namespace rty::plugins {

/// @addtogroup host
/// @{

/// One model of an engine plugin's catalog.
struct CatalogModel {
    std::string engine;                       ///< the engine plugin's name
    const models::ModelInfo* info = nullptr;  ///< the plugin's entry: name, URL, hash, license, sizes in bytes
    std::wstring path;                        ///< the file, if it's on disk in one of the folders; else empty
};

/// Every loaded engine's catalog, in the plugins' order, each model found or not in @p dirs (by its file name, the
/// URL's last part).
/// @param plugins The loaded plugins.
/// @param dirs The folders models are kept in, searched in order.
/// @return The models.
std::vector<CatalogModel> model_catalog(const Loader& plugins, const std::vector<std::wstring>& dirs);

/// @}

}  // namespace rty::plugins
