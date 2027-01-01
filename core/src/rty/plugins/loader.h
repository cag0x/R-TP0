#pragma once
/// @file
/// Loading plugin DLLs, checking them, and the Host each plugin instance talks to.
#include <windows.h>
#include <functional>
#include <memory>
#include <type_traits>
#include <string>
#include <vector>
#include "rty/core/render.h"
#include "rty/core/settings.h"
#include "rty/core/trace.h"
#include "rty/core/utf8.h"
#include "rty/plugins/plugin_api.h"

namespace rty::plugins {

/// @addtogroup host
/// @{

/// Why a plugin was rejected, for the app's own words about it.
enum class LoadError {
    None,          ///< it wasn't
    NotAPlugin,    ///< a DLL, but no R-TP0 plugin
    OtherVersion,  ///< built for another plugin ABI or with another compiler
    Twice,         ///< a plugin of its name is loaded already
    Other,         ///< anything else, such as a file that can't be loaded
};

/// A plugin DLL found by Loader::load_dir: loaded and checked, or rejected and why.
struct Plugin {
    std::wstring path;                   ///< the DLL
    std::string name;                    ///< from its Info, or the file name if it was rejected
    const Info* info = nullptr;          ///< nullptr: rejected
    std::string error;                   ///< why it was rejected, in technical words
    LoadError reason = LoadError::None;  ///< the same, for the app's own words
    /// The loaded DLL; nullptr when rejected.
    HMODULE dll = nullptr;
};

/// The Host each plugin instance gets. Must outlive the instance.
class PluginHost : public Host {
public:
    /// A host for one instance of a plugin.
    /// @param plugin_name The plugin's name.
    /// @param plugins_log The plugins' logger; the plugin's own derives from it.
    /// @param dir The plugin's own folder, holding its settings.ini.
    /// @param subtitle What subtitle() returns.
    /// @param set_field What set_field() calls, with the plugin's name first.
    PluginHost(const std::string& plugin_name, const logging::Logger& plugins_log, const std::wstring& dir,
               std::function<Subtitle()> subtitle,
               std::function<void(const std::string&, const std::string&, const std::string&)> set_field)
        : name_(plugin_name),
          log_(plugin_name, plugins_log),
          dir_(dir),
          settings_(dir + L"\\settings.ini", log_),
          subtitle_(std::move(subtitle)),
          set_field_(std::move(set_field)) {}
    const logging::Logger& log() const override { return log_; }
    /// Keeps the plugin's page after checking it (plugins::check_page); a bad page is logged and dropped.
    /// @param page The page.
    void register_settings_page(const SettingsPage& page) override;
    std::string setting(const std::string& key, const std::string& fallback) const override {
        return settings_.get("settings", key, fallback);
    }
    void set_setting(const std::string& key, const std::string& value) override {
        settings_.set("settings", key, value);
    }
    std::wstring data_dir() const override;
    Subtitle subtitle() const override { return subtitle_(); }
    bool tracing() const override { return trace::active(); }
    void trace_value(const std::string& track, double ms, double value) override {
        trace::value(name_ + "/" + track, ms, value);
    }
    void trace_event(const std::string& track, double ms, const std::string& text) override {
        trace::event(name_ + "/" + track, ms, text);
    }
    void set_field(const std::string& key, const std::string& value) override { set_field_(name_, key, value); }
    /// The plugin's settings file.
    /// @return Its store.
    settings::Store& store() { return settings_; }

    /// The plugin's name.
    /// @return The name.
    const std::string& name() const { return name_; }
    /// The page the plugin registered.
    /// @return The page, or nullptr if it registered none (or a bad one).
    const SettingsPage* page() const { return page_.get(); }

private:
    std::string name_;                    ///< the plugin's name
    logging::Logger log_;                 ///< the plugin's logger
    std::unique_ptr<SettingsPage> page_;  ///< the registered page, or nullptr
    std::wstring dir_;                    ///< the plugin's folder
    settings::Store settings_;            ///< its settings.ini
    std::function<Subtitle()> subtitle_;  ///< what subtitle() returns
    /// what set_field() calls, with the plugin's name
    std::function<void(const std::string&, const std::string&, const std::string&)> set_field_;
};

/// An Engine or Output made by a plugin, freed by that plugin's own destroy.
/// @tparam T models::Engine or outputs::Output.
template <class T>
struct Instance {
    std::unique_ptr<PluginHost> host;                              ///< the object's host; outlives the object
    std::unique_ptr<T, void (*)(void*)> object{nullptr, nullptr};  ///< the object, or nullptr if not made
};

/// Whether a plugin's name can be used. It goes into folder names, IPC commands and the settings pages' lookups, so:
/// 1 to 40 lowercase letters, digits and `-`, starting with a letter, and not one of the app's own pages (`input`,
/// `listening`, `shortcuts`), which are found by the same names (#246).
/// @param name The name from the plugin's Info; may be null.
/// @param why Says what's wrong with it, when it can't be used.
/// @return True if it can.
bool valid_name(const char* name, std::string& why);

/// Loads every plugin DLL it's pointed at and keeps the ones that pass the checks.
/// Rejected plugins are listed with the reason and unloaded; the app never calls into them.
class Loader {
public:
    /// A loader with no plugins yet.
    /// @param parent The logger this one derives from.
    /// @param settings_dir Where each plugin gets its folder, `settings_dir\<name>`.
    Loader(const logging::Logger& parent, std::wstring settings_dir)
        : log_("Plugins", parent), settings_dir_(std::move(settings_dir)) {}
    ~Loader();  ///< unloads the plugins: every Instance must be gone by then
    Loader(const Loader&) = delete;
    Loader& operator=(const Loader&) = delete;

    /// Loads every *.dll in a folder; a missing folder is fine.
    /// @param dir The folder.
    void load_dir(const std::wstring& dir);
    /// Every plugin found, loaded or rejected.
    /// @return The plugins, in load order.
    const std::vector<Plugin>& plugins() const { return plugins_; }
    /// A loaded plugin by name.
    /// @param name Its name.
    /// @return It, or nullptr if no loaded plugin has that name.
    const Plugin* find(const std::string& name) const;
    /// What each plugin's Host::subtitle() returns; set it before create(). By default the subtitle's defaults.
    std::function<Subtitle()> subtitle = [] {
        render::Style s;
        return Subtitle{s.sentences, s.linger_ms};
    };
    /// What a plugin's Host::set_field() calls (plugin, key, value), from any thread; the app queues it to the page.
    /// The default drops it (no pages: the bench, tests).
    std::function<void(const std::string& plugin, const std::string& key, const std::string& value)> set_field =
        [](const std::string&, const std::string&, const std::string&) {};

    /// Makes an engine, output, detector, denoiser or translator with a plugin, and its host.
    /// @tparam T models::Engine, outputs::Output, audio::Detector, audio::Denoiser or models::Translator.
    /// @param plugin The plugin.
    /// @return The instance; empty if the plugin was rejected or makes the other kind.
    template <class T>
    Instance<T> create(const Plugin& plugin) const {
        constexpr Kind kind = std::is_same_v<T, models::Engine>    ? Kind::Engine
                              : std::is_same_v<T, outputs::Output> ? Kind::Output
                              : std::is_same_v<T, audio::Detector> ? Kind::Detector
                              : std::is_same_v<T, audio::Denoiser> ? Kind::Denoiser
                                                                   : Kind::Translator;
        static_assert(kind != Kind::Translator || std::is_same_v<T, models::Translator>, "not a plugin kind");
        Instance<T> instance;
        if (!plugin.info || plugin.info->kind != kind) return instance;
        instance.host = std::make_unique<PluginHost>(plugin.name, log_, settings_dir_ + L"\\" + widen(plugin.name),
                                                     subtitle, set_field);
        instance.object = {(T*)plugin.info->create(*instance.host), plugin.info->destroy};
        return instance;
    }

private:
    /// Loads one DLL and checks it; adds it to plugins_ either way.
    /// @param path The DLL.
    void load(const std::wstring& path);

    logging::Logger log_;          ///< the plugins' logger
    std::wstring settings_dir_;    ///< where the plugins' folders go
    std::vector<Plugin> plugins_;  ///< every plugin found
};

/// @}

}  // namespace rty::plugins
