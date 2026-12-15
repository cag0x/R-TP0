/// @file
/// Implementation of rty/core/presets.h.
/// @ingroup core
#include "rty/core/presets.h"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include "rty/core/utf8.h"

namespace rty::presets {

bool read(const std::string& text, const std::string& id, const std::string& kind, Preset& out, std::string& why) {
    Preset p;
    if (!p.ini.parse(text, why)) return false;
    if (!p.ini.get(kind, "name", p.name) || p.name.empty()) {
        why = "no name in [" + kind + "]";
        return false;
    }
    p.id = id;
    out = std::move(p);
    return true;
}

std::vector<Preset> load(const std::vector<std::wstring>& dirs, const std::string& kind,
                         std::vector<std::string>& taken, const logging::Logger& log) {
    std::vector<Preset> all;
    for (auto& dir : dirs) {
        std::error_code ec;
        std::vector<std::filesystem::path> files;
        for (auto& e : std::filesystem::directory_iterator(dir, ec))
            if (e.path().extension() == L".ini") files.push_back(e.path());
        std::sort(files.begin(), files.end());  // the same order every run
        for (auto& f : files) {
            std::string id = narrow(f.stem().wstring()), why;
            std::transform(id.begin(), id.end(), id.begin(), [](unsigned char c) { return (char)std::tolower(c); });
            std::ifstream in(f, std::ios::binary);
            std::stringstream text;
            text << in.rdbuf();
            Preset p;
            if (std::find(taken.begin(), taken.end(), id) != taken.end())
                why = "its name " + id + " is taken";
            else if (!in || !read(text.str(), id, kind, p, why))
                why = why.empty() ? "can't be read" : why;
            if (!why.empty()) {
                LOG_WARN(log, "%s %s skipped: %s", kind.c_str(), narrow(f.wstring()).c_str(), why.c_str());
                continue;
            }
            p.file = f.wstring();
            taken.push_back(id);
            all.push_back(std::move(p));
        }
    }
    std::sort(all.begin(), all.end(), [](const Preset& a, const Preset& b) { return a.name < b.name; });
    return all;
}

const Preset* find(const std::vector<Preset>& all, const std::string& id) {
    for (auto& p : all)
        if (p.id == id) return &p;
    return nullptr;
}

/// A built-in preset from its text, which is known to be valid.
/// @param id Its id.
/// @param kind Its header section.
/// @param text Its INI text.
/// @return The preset.
static Preset builtin(const char* id, const char* kind, const char* text) {
    Preset p;
    std::string why;
    read(text, id, kind, p, why);
    return p;
}

/// The subtitle both built-in themes give "From the theme": today's look (render::Style's defaults).
#define RTY_THEME_SUBTITLE                                                                             \
    "[subtitle]\nfont=Segoe UI\ntext_color=#FFFFFFFF\nbackground_color=#000000C8\ntext_border=false\n" \
    "background_border=false\n"

const std::vector<Preset>& builtin_themes() {
    static const std::vector<Preset> all = {
        builtin("light", "theme",
                "[theme]\nname=Light\ndark=false\n"
                "[window]\nbg=#f3f3f3\nsurface=#fbfbfb\nsurface-2=#ffffff\ntext=#1a1a1a\nmuted=#5d5d5d\n"
                "accent=#005fb8\naccent-text=#ffffff\nfocus=#1a1a1a\nok=#0f7b0f\nwarn=#9d5d00\nerror=#c42b1c\n"
                "selected=#eaeaea\nradius=8\n" RTY_THEME_SUBTITLE),
        builtin("dark", "theme",
                "[theme]\nname=Dark\ndark=true\n"
                "[window]\nbg=#202020\nsurface=#2b2b2b\nsurface-2=#323232\ntext=#ffffff\nmuted=#c5c5c5\n"
                "accent=#60cdff\naccent-text=#000000\nfocus=#ffffff\nok=#6ccb5f\nwarn=#fce100\nerror=#ff99a4\n"
                "selected=#2d2d2d\nradius=8\n" RTY_THEME_SUBTITLE),
    };
    return all;
}

const std::vector<Preset>& builtin_styles() {
    static const std::vector<Preset> all = {
        builtin("classic", "style",
                "[style]\nname=Classic box\n[subtitle]\ntext_color=#FFFFFFFF\nbackground_color=#000000C8\n"
                "text_border=false\nbackground_border=false\n"),
        builtin("outline", "style",
                "[style]\nname=Outline, no box\n[subtitle]\ntext_color=#FFFFFFFF\nbackground_color=#00000000\n"
                "text_border=true\ntext_border_width=2\ntext_border_color=#000000FF\nbackground_border=false\n"),
        builtin("contrast", "style",
                "[style]\nname=High contrast\n[subtitle]\ntext_color=#FFFF00FF\nbackground_color=#000000FF\n"
                "text_border=false\nbackground_border=true\nbackground_border_width=2\n"
                "background_border_color=#FFFFFFFF\n"),
    };
    return all;
}

Preset resolved(const Preset& theme) {
    std::string dark;
    theme.ini.get("theme", "dark", dark);
    Preset full = *find(builtin_themes(), dark == "true" ? "dark" : "light");
    full.id = theme.id;
    full.name = theme.name;
    full.file = theme.file;
    for (auto& section : {"theme", "window", "subtitle"})
        for (auto& [k, v] : theme.ini.section(section)) full.ini.set(section, k, v);
    return full;
}

bool font_installed(const std::wstring& face) {
    LOGFONTW query{};
    query.lfCharSet = DEFAULT_CHARSET;
    wcsncpy(query.lfFaceName, face.c_str(), LF_FACESIZE - 1);
    bool found = false;
    HDC dc = GetDC(nullptr);
    EnumFontFamiliesExW(
        dc, &query, [](const LOGFONTW*, const TEXTMETRICW*, DWORD, LPARAM found) { return *(bool*)found = true, 0; },
        (LPARAM)&found, 0);
    ReleaseDC(nullptr, dc);
    return found;
}

std::vector<std::pair<std::string, std::string>> style_values(const render::Style& style) {
    std::vector<std::pair<std::string, std::string>> out{{"font", narrow(style.font)}};
    for (auto& f : render::INT_FIELDS) out.push_back({f.key, std::to_string(style.*f.field)});
    for (auto& f : render::COLOR_FIELDS) out.push_back({f.key, color::format(style.*f.field)});
    for (auto& f : render::BOOL_FIELDS) out.push_back({f.key, style.*f.field ? "true" : "false"});
    return out;
}

void apply_style(const std::function<bool(const std::string&, std::string&)>& get, render::Style& style,
                 std::vector<std::string>& problems) {
    std::string v;
    if (get("font", v) && !v.empty()) {
        std::wstring face = widen(v);
        if (font_installed(face))
            style.font = face;
        else {
            problems.push_back("font \"" + v + "\" isn't installed: " + narrow(FALLBACK_FONT) + " instead");
            style.font = FALLBACK_FONT;
        }
    }
    for (auto& f : render::INT_FIELDS) {
        if (!get(f.key, v) || v.empty()) continue;
        char* end = nullptr;
        long n = std::strtol(v.c_str(), &end, 10);
        if (*end == 0 && n >= f.min && n <= f.max)
            style.*f.field = (int)n;
        else
            problems.push_back(std::string(f.key) + " \"" + v + "\" ignored: not " + std::to_string(f.min) + ".." +
                               std::to_string(f.max));
    }
    for (auto& f : render::COLOR_FIELDS) {
        color::Rgba c;
        if (!get(f.key, v) || v.empty()) continue;
        if (color::parse(v, c))
            style.*f.field = c;
        else
            problems.push_back(std::string(f.key) + " \"" + v + "\" ignored: not a color");
    }
    for (auto& f : render::BOOL_FIELDS) {
        if (!get(f.key, v) || v.empty()) continue;
        if (v == "true" || v == "false")
            style.*f.field = v == "true";
        else
            problems.push_back(std::string(f.key) + " \"" + v + "\" ignored: not true or false");
    }
}

void apply_style(const settings::Ini& ini, const std::string& section, render::Style& style,
                 std::vector<std::string>& problems) {
    apply_style([&](const std::string& k, std::string& v) { return ini.get(section, k, v); }, style, problems);
}

bool style_matches(const settings::Ini& ini, const std::string& section, const render::Style& style) {
    render::Style applied = style;
    std::vector<std::string> ignored;
    apply_style(ini, section, applied, ignored);
    return style_values(applied) == style_values(style);
}

}  // namespace rty::presets
