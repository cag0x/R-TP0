#pragma once
// What a plugin DLL and the app share. Plugins are built with this repo's toolchain (rty_add_plugin), so C++ types
// may cross the boundary; the magic, ABI version and compiler in Info make sure that's really the case.
// Rules for plugin code: no exception may leave a plugin function, and only the plugin frees what it made.
#include <cstddef>
#include <cstdint>
#include "core/logging.h"
#include "models/engine.h"
#include "outputs/output.h"

#define RTY_PLUGIN_MAGIC "RTYPLUG"

namespace rty::plugins {

// Bump whenever anything in this file, engine.h, output.h or logging.h's Logger/Backend changes shape.
constexpr uint32_t ABI_VERSION = 1;

enum class Kind : uint32_t { Engine = 1, Output = 2 };

// What the app offers each plugin.
class Host {
public:
    virtual ~Host() = default;
    // The plugin's logger, tagged [plugin-name][Plugins][App]. Derive any other logger in the plugin from it.
    virtual const logging::Logger& log() const = 0;
};

// What rty_plugin_info() returns. The first three fields never move, so any version of the app can read them.
struct Info {
    char magic[8];             // RTY_PLUGIN_MAGIC
    uint32_t abi_version;      // ABI_VERSION when the plugin was built
    char compiler[128];        // __VERSION__ of the plugin's compiler
    Kind kind;
    const char* name;
    const char* version;
    const char* license;
    const models::ModelInfo* models;  // engine plugins: the model catalog
    size_t model_count;
    void* (*create)(Host& host);       // a new models::Engine* or outputs::Output*, by kind
    void (*destroy)(void* object);
};

using InfoFunction = const Info* (*)();
constexpr const char* INFO_EXPORT = "rty_plugin_info";

}  // namespace rty::plugins

// Every plugin defines these; rty_add_plugin() wires them into the plugin's Info.
void* rty_plugin_create(rty::plugins::Host& host);
void rty_plugin_destroy(void* object);
// Engine plugins also define their catalog.
extern const rty::models::ModelInfo rty_plugin_models[];
extern const size_t rty_plugin_model_count;
