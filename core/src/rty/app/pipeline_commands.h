#pragma once
/// @file
/// The pipeline's commands (#281): `live`, `capture`, `devices`, `model`, `transcribe`, `detect`, `result`, `play` and
/// `fetch`.
#include <functional>
#include <string>
#include <utility>
#include <vector>
#include "rty/app/commands.h"
#include "rty/app/pipeline.h"
#include "rty/core/audio_capture.h"
#include "rty/core/cfar.h"
#include "rty/core/speech.h"
#include "rty/models/engine.h"
#include "rty/outputs/router.h"
#include "rty/plugins/loader.h"

namespace rty::app {

/// @addtogroup app
/// @{

/// An engine's catalog model not on disk: the Model choice's label, where to get it and where it goes.
struct CatalogModel {
    std::string label;   ///< the Model choice's label
    std::string name;    ///< the model's name in the engine's catalog
    std::string url;     ///< where to download it
    std::string sha256;  ///< its hash, checked after the download
    std::wstring path;   ///< `<g_models_dir>\<file>`
};

/// What the pipeline's commands use of main's. The references are main's own variables: they're set by the time
/// Stage::Plugins is reached, and read only when a command runs.
struct PipelineState {
    Pipeline* const& pipeline;                                          ///< listening
    outputs::Router* const& router;                                     ///< the outputs
    std::vector<plugins::Instance<models::Engine>>& engines;            ///< one instance of each engine plugin
    const std::vector<std::pair<std::string, audio::Device>>& sources;  ///< the Listen to choices
    const std::vector<std::pair<std::string, std::wstring>>& models;    ///< Model choice label -> model file
    const std::vector<CatalogModel>& catalog;                           ///< the models on offer, not on disk
    const std::string& fetching;                                        ///< the model downloading, while one is
    std::string& loaded_model;                                          ///< load_key() of the last load
    std::function<audio::CfarConfig()> listen;                          ///< the speech detection settings now
    std::function<void()> stop_listening;                               ///< stops the pipeline
    /// What a load depends on, from the engine plugin's name and the model file.
    std::function<std::string(const std::string& engine, const std::string& path)> load_key;
    std::function<audio::Detector*()> voice_detector;      ///< the voice model's detector, or nullptr
    std::function<bool(const CatalogModel&)> start_fetch;  ///< starts downloading one; false if one already is
    std::function<bool()> cancel_fetch;                    ///< false if nothing is downloading
    std::function<std::string()> fetch_state;              ///< the `fetch state` reply
};

/// Registers the pipeline's commands.
/// @param dispatcher Where.
/// @param state What they use of main's.
void register_pipeline_commands(commands::Dispatcher& dispatcher, PipelineState state);

/// @}

}  // namespace rty::app
