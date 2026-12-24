/// @file
/// Implementation of rty/plugins/loader.h.
/// @ingroup host
#include "rty/plugins/loader.h"
#include "rty/core/lang.h"
#include "rty/core/utf8.h"
#include "rty/plugins/fields.h"
#include <cstring>
#include <filesystem>

namespace rty::plugins {

bool valid_name(const char* name, std::string& why) {
    if (!name || !*name) return why = narrow(lang::text("loader.no_name")), false;
    std::string n = name;
    bool ok = n.size() <= 40 && n[0] >= 'a' && n[0] <= 'z';
    for (char c : n) ok = ok && ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-');
    if (!ok) return why = narrow(lang::text("loader.bad_name", {{"name", widen(n)}})), false;
    for (const char* own : {"input", "listening", "shortcuts"})
        if (n == own) return why = narrow(lang::text("loader.page_name", {{"name", widen(n)}})), false;
    return true;
}

Loader::~Loader() {
    for (auto& p : plugins_)
        if (p.dll) FreeLibrary(p.dll);
}

void Loader::load_dir(const std::wstring& dir) {
    bool any = false;
    std::error_code ec;
    for (auto& entry : std::filesystem::directory_iterator(dir, ec))
        if (_wcsicmp(entry.path().extension().c_str(), L".dll") == 0) any = true, load(entry.path());
    if (!any) LOG_DEBUG(log_, "no plugins in %s", narrow(dir).c_str());
}

/// Windows' own description of an error code, e.g. "%1 is not a valid Win32 application."
/// @param code The error code, from GetLastError().
/// @return The description.
static std::string error_text(DWORD code) {
    wchar_t* text = nullptr;
    FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr,
                   code, 0, (LPWSTR)&text, 0, nullptr);
    std::string out = text ? narrow(text) : "";
    LocalFree(text);
    while (!out.empty() && (out.back() == '\n' || out.back() == '\r' || out.back() == ' ')) out.pop_back();
    return out;
}

void Loader::load(const std::wstring& given) {
    // LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR needs a full path: a relative one fails with error 87 (#214).
    // GetFullPathNameW, not std::filesystem::absolute: MinGW's mangles a UNC path (\\wsl.localhost\...).
    wchar_t full[MAX_PATH * 4];
    DWORD n = GetFullPathNameW(given.c_str(), (DWORD)std::size(full), full, nullptr);
    const std::wstring path = n && n < std::size(full) ? std::wstring(full, n) : given;
    Plugin p;
    p.path = path;
    p.name = narrow(std::filesystem::path(path).filename());
    auto reject = [&](LoadError reason, const std::string& why) {
        p.error = why;
        p.reason = reason;
        if (p.dll) FreeLibrary(p.dll);
        p.dll = nullptr;
        p.info = nullptr;
        LOG_WARN(log_, "rejected %s: %s", narrow(path).c_str(), why.c_str());
        plugins_.push_back(p);
    };

    // Look for the plugin's own DLL dependencies next to it.
    // A broken file must be rejected, not answered with Windows' "Bad Image" dialog (0xC000012F).
    DWORD old_mode;
    SetThreadErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX, &old_mode);
    p.dll = LoadLibraryExW(path.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
    DWORD load_error = GetLastError();
    SetThreadErrorMode(old_mode, nullptr);
    if (!p.dll)
        return reject(LoadError::Other, "can't load it (Windows error " + std::to_string(load_error) + ": " +
                                            error_text(load_error) + ")");
    auto info_fn = (InfoFunction)(void*)GetProcAddress(p.dll, INFO_EXPORT);
    if (!info_fn) return reject(LoadError::NotAPlugin, "not an R-TP0 plugin (no rty_plugin_info export)");
    const Info* info = info_fn();
    // Only the first three fields are read before they pass: they're the ones that never move.
    if (!info || std::memcmp(info->magic, RTY_PLUGIN_MAGIC, sizeof info->magic) != 0)
        return reject(LoadError::NotAPlugin, "not an R-TP0 plugin (wrong magic)");
    if (info->abi_version != ABI_VERSION)
        return reject(LoadError::OtherVersion, "built for plugin ABI " + std::to_string(info->abi_version) +
                                                   ", this app needs " + std::to_string(ABI_VERSION) +
                                                   ": rebuild it with make plugin <its folder>");
    if (std::strncmp(info->compiler, __VERSION__, sizeof info->compiler) != 0)
        return reject(LoadError::OtherVersion, std::string("built with compiler \"") + info->compiler +
                                                   "\", this app with \"" + __VERSION__ +
                                                   "\": rebuild it with make plugin <its folder>");
    if (kind_name(info->kind) == std::string("unknown")) return reject(LoadError::Other, "unknown plugin kind");
    std::string bad_name;
    if (!valid_name(info->name, bad_name)) return reject(LoadError::Other, bad_name);
    if (find(info->name))
        return reject(LoadError::Twice, std::string("a plugin named ") + info->name + " is already loaded");

    p.info = info;
    p.name = info->name;
    LOG_INFO(log_, "loaded %s %s (%s, %s) from %s", info->name, info->version, kind_name(info->kind), info->license,
             narrow(path).c_str());
    plugins_.push_back(p);
}

void PluginHost::register_settings_page(const SettingsPage& page) {
    std::string why;
    if (page_) {
        LOG_ERROR(log_, "registered a second settings page (%s): ignored", page.title.c_str());
    } else if (!check_page(page, why)) {
        LOG_ERROR(log_, "settings page \"%s\" rejected: %s", page.title.c_str(), why.c_str());
    } else {
        page_ = std::make_unique<SettingsPage>(page);
        LOG_DEBUG(log_, "registered settings page \"%s\" with %zu fields", page.title.c_str(), page.fields.size());
    }
}

std::wstring PluginHost::data_dir() const {
    std::error_code ec;
    std::filesystem::create_directories(dir_, ec);
    return dir_;
}

const Plugin* Loader::find(const std::string& name) const {
    for (auto& p : plugins_)
        if (p.info && p.name == name) return &p;
    return nullptr;
}

}  // namespace rty::plugins
