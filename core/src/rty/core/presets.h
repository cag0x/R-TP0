#pragma once
/// @file
/// Themes and subtitle styles as INI files (issue #80): reading them, the built-in ones, and a subtitle style's
/// values as settings keys.
/// @ingroup core
#include <functional>
#include <string>
#include <utility>
#include <vector>
#include "rty/core/logging.h"
#include "rty/core/render.h"
#include "rty/core/settings.h"

/// Themes, subtitle styles and ready-made setups: named INI files.
namespace rty::presets {

/// @addtogroup core
/// @{

/// A theme, a subtitle style or a ready-made setup: an INI file with a header section naming it.
struct Preset {
    std::string id;     ///< what IPC and settings.ini call it: the file's name without .ini, or a built-in's id
    std::string name;   ///< what the user sees: the header section's `name`
    settings::Ini ini;  ///< the whole file
    std::wstring file;  ///< where it was read from; empty for a built-in
};

/// Reads a preset from INI text.
/// @param text The file's text.
/// @param id Its id.
/// @param kind The header section that must name it ("theme", "style", "setup").
/// @param out Gets the preset.
/// @param why What's wrong, on failure.
/// @return False if it isn't valid INI or has no `name` in its header section.
bool read(const std::string& text, const std::string& id, const std::string& kind, Preset& out, std::string& why);

/// Reads every *.ini file in some folders. A file that can't be read, or whose id is already taken (by a built-in or
/// an earlier file), is logged and skipped.
/// @param dirs The folders, in order; missing ones are fine.
/// @param kind The header section, as for read().
/// @param taken Ids already in use; the files' ids are added to it.
/// @param log Where skipped files are reported.
/// @return The presets, sorted by name.
std::vector<Preset> load(const std::vector<std::wstring>& dirs, const std::string& kind,
                         std::vector<std::string>& taken, const logging::Logger& log);

/// [window] keys a theme may not set, because they'd change the layout (greta, 2026-12-12): the window font stays
/// Segoe UI Variable, or Segoe UI on Windows 10.
inline const char* const WINDOW_IGNORED[] = {"font", "spacing"};

/// A preset by id.
/// @param all The presets.
/// @param id Its id.
/// @return It, or nullptr.
const Preset* find(const std::vector<Preset>& all, const std::string& id);

/// The built-in themes: "light" and "dark", with every token (SPEC section 4) and a full [subtitle]. A theme sets
/// what's drawn (colors, radius), not the layout: WINDOW_IGNORED keys are skipped.
/// @return Them.
const std::vector<Preset>& builtin_themes();

/// The built-in subtitle styles (SPEC section 5): "classic", "outline", "contrast". "From the theme" isn't one: it's
/// the theme's own [subtitle].
/// @return Them.
const std::vector<Preset>& builtin_styles();

/// A theme with the tokens it leaves out taken from built-in Light or Dark (its [theme] `dark` picks which).
/// @param theme The theme.
/// @return The full theme.
Preset resolved(const Preset& theme);

/// Whether a font family is installed.
/// @param face The family's name.
/// @return True if it is.
bool font_installed(const std::wstring& face);

/// The font used when a theme's or style's font isn't installed (Segoe UI Variable is Windows 11 only).
inline const wchar_t* const FALLBACK_FONT = L"Segoe UI";

/// A subtitle style as settings keys and values ([style] in settings.ini, [subtitle] in a theme or style file).
/// @param style The style.
/// @return Every key with its value, in the Settings page's order.
std::vector<std::pair<std::string, std::string>> style_values(const render::Style& style);

/// Sets a subtitle style from settings keys. Values that aren't valid are reported and skipped; a font that isn't
/// installed becomes FALLBACK_FONT, reported too.
/// @param get Looks up one key: returns false if it isn't there.
/// @param style The style to change; keys that aren't there leave it as it is.
/// @param problems Gets one line per value skipped or replaced.
void apply_style(const std::function<bool(const std::string&, std::string&)>& get, render::Style& style,
                 std::vector<std::string>& problems);

/// Applies an INI section's subtitle keys to a style (apply_style() over the section).
/// @param ini The file.
/// @param section The section ("subtitle").
/// @param style The style to change.
/// @param problems Gets one line per value skipped or replaced.
void apply_style(const settings::Ini& ini, const std::string& section, render::Style& style,
                 std::vector<std::string>& problems);

/// Whether a style is what an INI section would make it, so the user hasn't changed it by hand since.
/// @param ini The file.
/// @param section The section ("subtitle").
/// @param style The current style.
/// @return True if applying the section would change nothing.
bool style_matches(const settings::Ini& ini, const std::string& section, const render::Style& style);

/// @}

}  // namespace rty::presets
