#include "rty/app/plugins_page.h"
#include <shellapi.h>
#include <filesystem>
#include "rty/core/utf8.h"

namespace rty::app {

/// A plugin's kind as the user reads it in Details.
/// @param kind The kind.
/// @return "Engine", "Output", "Detector" or "Denoiser".
static std::wstring kind_label(plugins::Kind kind) {
    std::string k = plugins::kind_name(kind);
    if (!k.empty()) k[0] = (char)std::toupper((unsigned char)k[0]);
    return widen(k);
}

/// The glyph a plugin asked for ("E8BD", hex), or the plugins' own.
/// @param hex The plugin's Info::icon.
/// @return The glyph.
static wchar_t glyph(const char* hex) {
    unsigned long v = hex && *hex ? std::strtoul(hex, nullptr, 16) : 0;
    return v > 0 && v <= 0xFFFF ? (wchar_t)v : (wchar_t)0xEA86;  // Puzzle, as the navigation's Plugins
}

std::wstring PluginsPage::plain_error(const std::string& plugin, const std::string& error) {
    std::wstring who = L"\"" + widen(plugin) + L"\" ";
    if (error.rfind("built for plugin ABI", 0) == 0 || error.rfind("built with compiler", 0) == 0)
        return who + L"couldn't start. It was made for another version of R-TP0. Look for a newer version of it.";
    if (error.rfind("not an R-TP0 plugin", 0) == 0)
        return who + L"isn't an R-TP0 plugin. You can take it out of the plugins folder.";
    if (error.find("is already loaded") != std::string::npos)
        return who + L"is in the plugins folders twice. The first one found is used.";
    return who + L"couldn't start. Show advanced settings below says why.";
}

PluginsPage::PluginsPage(HINSTANCE inst, HWND parent, const Fonts& fonts, const Palette& palette, Setup setup)
    : setup_(std::move(setup)), view_(inst, parent, fonts, palette) {
    Page& p = view_;
    p.intro(L"Plugins add what R-TP0 can do: speech models, places to send subtitles, themes.");
    std::wstring errors;
    for (auto& pl : setup_.loader->plugins())
        if (!pl.info) errors += (errors.empty() ? L"" : L"\n") + plain_error(pl.name, pl.error);
    if (!errors.empty()) p.info(Page::Info::Error, errors);

    p.group(L"");
    for (auto& pl : setup_.loader->plugins()) {
        if (!pl.info) continue;
        const plugins::Info& info = *pl.info;
        std::wstring label = *info.display_name ? widen(info.display_name) : widen(pl.name);
        std::wstring desc = widen(info.description);
        auto add_sentence = [&](const wchar_t* s) { desc += (desc.empty() ? L"" : L" ") + std::wstring(s); };
        std::string name = pl.name;
        switch (info.kind) {
        case plugins::Kind::Output: {
            Page::RowId r = p.row(label, desc, -1, glyph(info.icon));
            HWND t = p.add_toggle(r, false, [this, name](bool on) {
                if (setup_.switch_output) setup_.switch_output(name, on);
            });
            outputs_.push_back({name, t});
            if (!target(name).empty()) p.add_link(r, [this, name] { setup_.go(target(name)); });
            break;
        }
        case plugins::Kind::Engine:
        case plugins::Kind::Detector:
        case plugins::Kind::Denoiser: {
            add_sentence(info.kind == plugins::Kind::Engine ? L"Settings are on Speech model."
                                                            : L"Settings are on Home › Speech detection.");
            Page::RowId r = p.row(label, desc, -1, glyph(info.icon));
            if (setup_.in_use && setup_.in_use(name)) p.add_text(r, L"In use");
            p.add_link(r, [this, name] { setup_.go(target(name)); });
            break;
        }
        }
    }
    for (auto& t : setup_.themes) {
        std::string from = t.plugin;
        if (const plugins::Plugin* pl = setup_.loader->find(t.plugin); pl && pl->info && *pl->info->display_name)
            from = pl->info->display_name;
        Page::RowId r = p.row(widen(t.name), L"A theme from " + widen(from) + L". Pick it on Subtitles.", -1, 0xE790);
        p.add_text(r, L"Theme");
        p.add_link(r, [this] { setup_.go("subtitles"); });
    }

    p.group(L"Add plugins");
    Page::RowId add = p.row(L"Add a plugin", L"Put the plugin in the plugins folder, then restart R-TP0");
    p.add_button(add, L"Open plugins folder", [this] {
        std::error_code ec;
        std::filesystem::create_directories(setup_.plugins_dir, ec);  // Explorer can't open a folder not there yet
        ShellExecuteW(nullptr, L"open", setup_.plugins_dir.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    });

    p.advanced_row(L"Plugin file names, versions, and why one didn't load");
    p.group(L"Details", true);
    for (auto& pl : setup_.loader->plugins()) {
        std::filesystem::path file(pl.path);
        std::wstring where = file.parent_path().filename().wstring() + L"\\" + file.filename().wstring();
        if (!pl.info) {
            p.row(widen(pl.name), L"Not loaded: " + widen(pl.error) + L" · " + where);
            continue;
        }
        std::wstring head = kind_label(pl.info->kind);
        Page::RowId r =
            p.row(widen(pl.name) + L" " + widen(pl.info->version),
                  head + L" · " + (pl.info->kind == plugins::Kind::Output ? L"off" : L"loaded") + L" · " + where);
        for (auto& o : outputs_)
            if (o.name == pl.name) {
                o.detail = r;
                o.detail_head = head;
                o.where = where;
            }
    }
    p.arrange();
}

void PluginsPage::refresh(const std::vector<outputs::Router::Row>& rows) {
    for (auto& o : outputs_)
        for (auto& row : rows) {
            if (row.name != o.name) continue;
            SendMessageW(o.toggle, BM_SETCHECK, row.running ? BST_CHECKED : BST_UNCHECKED, 0);
            InvalidateRect(o.toggle, nullptr, TRUE);
            if (o.detail >= 0)
                view_.set_description(o.detail, o.detail_head + L" · " + widen(row.status) + L" · " + o.where);
        }
}

bool PluginsPage::toggle(const std::string& output, bool on) {
    for (auto& o : outputs_)
        if (o.name == output) {
            if (setup_.switch_output) setup_.switch_output(output, on);
            return true;
        }
    return false;
}

std::string PluginsPage::target(const std::string& name) const {
    if (name == "folder") return narrow(setup_.plugins_dir);
    if (name.rfind("theme:", 0) == 0) return "subtitles";
    const plugins::Plugin* pl = setup_.loader->find(name);
    if (!pl || !pl->info) return "";
    switch (pl->info->kind) {
    case plugins::Kind::Engine:
        return "speech model";
    case plugins::Kind::Detector:
    case plugins::Kind::Denoiser:
        return "speech detection";
    case plugins::Kind::Output:
        break;
    }
    return setup_.page_of ? setup_.page_of(name) : "";
}

}  // namespace rty::app
