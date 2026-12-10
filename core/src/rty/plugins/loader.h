#pragma once
#include <windows.h>
#include <memory>
#include <type_traits>
#include <string>
#include <vector>
#include "rty/core/settings.h"
#include "rty/core/trace.h"
#include "rty/core/utf8.h"
#include "rty/plugins/plugin_api.h"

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
    // dir: the plugin's own folder, holding its settings.ini.
    PluginHost(const std::string& plugin_name, const logging::Logger& plugins_log, const std::wstring& dir)
        : name_(plugin_name), log_(plugin_name, plugins_log), dir_(dir), settings_(dir + L"\\settings.ini", log_) {}
    const logging::Logger& log() const override { return log_; }
    void register_settings_page(const SettingsPage& page) override;  // checked; a bad page is logged and dropped
    std::string setting(const std::string& key, const std::string& fallback) const override {
        return settings_.get("settings", key, fallback);
    }
    void set_setting(const std::string& key, const std::string& value) override {
        settings_.set("settings", key, value);
    }
    std::wstring data_dir() const override;
    bool tracing() const override { return trace::active(); }
    void trace_value(const std::string& track, double ms, double value) override {
        trace::value(name_ + "/" + track, ms, value);
    }
    void trace_event(const std::string& track, double ms, const std::string& text) override {
        trace::event(name_ + "/" + track, ms, text);
    }
    settings::Store& store() { return settings_; }

    const std::string& name() const { return name_; }
    const SettingsPage* page() const { return page_.get(); }

private:
    std::string name_;
    logging::Logger log_;
    std::unique_ptr<SettingsPage> page_;
    std::wstring dir_;
    settings::Store settings_;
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
    // settings_dir: where each plugin gets its folder, settings_dir\\<name>.
    Loader(const logging::Logger& parent, std::wstring settings_dir)
        : log_("Plugins", parent), settings_dir_(std::move(settings_dir)) {}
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
        instance.host = std::make_unique<PluginHost>(plugin.name, log_, settings_dir_ + L"\\" + widen(plugin.name));
        instance.object = {(T*)plugin.info->create(*instance.host), plugin.info->destroy};
        return instance;
    }

private:
    void load(const std::wstring& path);

    logging::Logger log_;
    std::wstring settings_dir_;
    std::vector<Plugin> plugins_;
};

}  // namespace rty::plugins
