#pragma once
#include <windows.h>
#include <memory>
#include <type_traits>
#include <string>
#include <vector>
#include "plugins/plugin_api.h"

namespace rty::plugins {

struct Plugin {
    std::wstring path;
    std::string name;            // from its Info, or the file name if it was rejected
    const Info* info = nullptr;  // nullptr: rejected
    std::string error;           // why it was rejected
    HMODULE module = nullptr;
};

// The Host each plugin instance gets. Must outlive the instance.
class PluginHost : public Host {
public:
    PluginHost(const std::string& plugin_name, const logging::Logger& plugins_log)
        : name_(plugin_name), log_(plugin_name, plugins_log) {}
    const logging::Logger& log() const override { return log_; }
    void register_settings_page(const SettingsPage& page) override;  // checked; a bad page is logged and dropped

    const std::string& name() const { return name_; }
    const SettingsPage* page() const { return page_.get(); }

private:
    std::string name_;
    logging::Logger log_;
    std::unique_ptr<SettingsPage> page_;
};

// An Engine or Output made by a plugin, freed by that plugin's own destroy.
template <class T>
struct Instance {
    std::unique_ptr<PluginHost> host;
    std::unique_ptr<T, void (*)(void*)> object{nullptr, nullptr};
};

// Loads every plugin DLL it's pointed at and keeps the ones that pass the checks.
// Rejected plugins are listed with the reason and unloaded; the app never calls into them.
class Loader {
public:
    explicit Loader(const logging::Logger& parent) : log_("Plugins", parent) {}
    ~Loader();  // unloads the plugins: every Instance must be gone by then
    Loader(const Loader&) = delete;
    Loader& operator=(const Loader&) = delete;

    void load_dir(const std::wstring& dir);  // every *.dll in dir; a missing dir is fine
    const std::vector<Plugin>& plugins() const { return plugins_; }
    const Plugin* find(const std::string& name) const;  // loaded plugins only

    template <class T>
    Instance<T> create(const Plugin& plugin) const {
        constexpr Kind kind = std::is_same_v<T, models::Engine> ? Kind::Engine : Kind::Output;
        Instance<T> instance;
        if (!plugin.info || plugin.info->kind != kind) return instance;
        instance.host = std::make_unique<PluginHost>(plugin.name, log_);
        instance.object = {(T*)plugin.info->create(*instance.host), plugin.info->destroy};
        return instance;
    }

private:
    void load(const std::wstring& path);

    logging::Logger log_;
    std::vector<Plugin> plugins_;
};

}  // namespace rty::plugins
