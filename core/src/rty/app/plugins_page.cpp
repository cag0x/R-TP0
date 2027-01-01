#include "rty/app/plugins_page.h"

#include <algorithm>
#include <shellapi.h>
#include <filesystem>
#include "rty/app/page_ids.h"
#include "rty/core/lang.h"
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

/// Why the advanced part, where the loader's own words are.
static const wchar_t* const SEE_WHY = L"Turn on Show advanced settings at the bottom of this page to see why.";

std::wstring PluginsPage::plain_reason(plugins::LoadError error) {
    if (error == plugins::LoadError::OtherVersion)
        return L"made for another version of R-TP0. Look for a newer version.";
    if (error == plugins::LoadError::NotAPlugin)
        return L"not an R-TP0 plugin. You can take it out of the plugins folder.";
    if (error == plugins::LoadError::Twice) return L"in the plugins folders twice. The first one found is used.";
    return L"couldn't load. " + std::wstring(SEE_WHY);
}

std::wstring PluginsPage::plain_error(const std::string& plugin, plugins::LoadError error) {
    std::wstring who = L"\"" + widen(plugin) + L"\" ";
    if (error == plugins::LoadError::OtherVersion)
        return who + L"couldn't start. It was made for another version of R-TP0. Look for a newer version of it.";
    if (error == plugins::LoadError::NotAPlugin)
        return who + L"isn't an R-TP0 plugin. You can take it out of the plugins folder.";
    if (error == plugins::LoadError::Twice)
        return who + L"is in the plugins folders twice. The first one found is used.";
    return who + L"couldn't start. " + SEE_WHY;
}

/// An engine's or the voice model's row: whether the app uses it now.
/// @param used It does.
/// @return The row's text.
static const wchar_t* usage_text(bool used) { return used ? L"In use" : L"Not in use"; }

PluginsPage::PluginsPage(HINSTANCE inst, HWND parent, const Fonts& fonts, const Palette& palette, Setup setup)
    : setup_(std::move(setup)), view_(inst, parent, fonts, palette) {
    Page& p = view_;
    p.intro(
        L"Plugins add what R-TP0 can do: speech models, places to send subtitles, speech detectors, noise "
        L"filters, and themes");
    // One failure: a sentence. More: a count, then a line each.
    std::vector<const plugins::Plugin*> failed;
    for (auto& pl : setup_.loader->plugins())
        if (!pl.info) failed.push_back(&pl);
    if (failed.size() == 1) {
        info_ = plain_error(failed[0]->name, failed[0]->reason);
        p.info(Page::Info::Error, info_);
    }
    if (failed.size() > 1) {
        std::wstring title = std::to_wstring(failed.size()) + L" plugins couldn't start", text;
        for (auto* pl : failed)
            text += (text.empty() ? L"" : L"\n") + std::wstring(L"\u2022 ") + widen(pl->name) + L": " +
                    plain_reason(pl->reason);
        p.info(Page::Info::Error, text, title);  // the count in bold, a line each under it
        info_ = title + L"\n" + text;
    }

    // Speech models, speech detection, outputs, then the rest; by name within each (greta, P2).
    auto label_of = [](const plugins::Plugin& pl) {
        return *pl.info->display_name ? widen(pl.info->display_name) : widen(pl.name);
    };
    auto rank = [](plugins::Kind k) {
        return k == plugins::Kind::Engine ? 0 : k == plugins::Kind::Detector ? 1 : k == plugins::Kind::Output ? 2 : 3;
    };
    std::vector<const plugins::Plugin*> loaded;
    for (auto& pl : setup_.loader->plugins())
        if (pl.info) loaded.push_back(&pl);
    std::stable_sort(loaded.begin(), loaded.end(), [&](const plugins::Plugin* a, const plugins::Plugin* b) {
        int ra = rank(a->info->kind), rb = rank(b->info->kind);
        return ra != rb ? ra < rb : lstrcmpiW(label_of(*a).c_str(), label_of(*b).c_str()) < 0;
    });

    p.group(L"");
    for (const plugins::Plugin* plp : loaded) {
        const plugins::Plugin& pl = *plp;
        const plugins::Info& info = *pl.info;
        std::wstring label = label_of(pl);
        std::wstring desc = widen(info.description);
        if (!desc.empty() && desc.back() == L'.') desc.pop_back();  // no final period (greta, D16)
        auto add_sentence = [&](const wchar_t* s) { desc += (desc.empty() ? L"" : L". ") + std::wstring(s); };
        std::string name = pl.name;
        // Its page's name as the user reads it. shortcut: every engine's settings are on Speech model.
        std::wstring page_title = info.kind == plugins::Kind::Engine ? L"Speech model"
                                  : setup_.title_of                  ? setup_.title_of(name)
                                                                     : L"";
        switch (info.kind) {
        case plugins::Kind::Output: {
            add_sentence(L"Settings: Subtitles \u203a Where subtitles go");
            Page::RowId r = p.row(label, desc, -1, glyph(info.icon));
            p.set_id(r, name);
            HWND t = p.add_toggle(r, false, [this, name](bool on) {
                if (setup_.switch_output) setup_.switch_output(name, on);
            });
            outputs_.push_back({name, t});
            if (!target(name).empty()) p.add_link(r, [this, name] { setup_.go(target(name)); });
            break;
        }
        case plugins::Kind::Engine:
        case plugins::Kind::Detector:
        case plugins::Kind::Denoiser:
        case plugins::Kind::Translator: {
            // Where its settings are; detectors (but the voice model) and noise filters aren't in the live chain until
            // #66.
            // The voice model's one setting sits under Find speech by on Listening, not on a page of its own (#337).
            std::wstring where = name == "silero" ? lang::text("listening.find") : page_title;  // not shown
            if (!where.empty()) add_sentence((L"Settings: Listening \u203a " + where).c_str());
            Page::RowId r = p.row(label, desc, -1, glyph(info.icon));
            // shortcut: other detectors and noise filters can't be put in the live chain until #66, translators until
            // #87; then In use / Not in use. The voice model already can (#280): Find speech by.
            if (info.kind == plugins::Kind::Engine || name == "silero")      // not shown
                usage_.push_back({name, p.add_text(r, usage_text(false))});  // the longer text sets the width
            else
                p.add_text(r, L"Can't be used yet");
            if (!target(name).empty()) p.add_link(r, [this, name] { setup_.go(target(name)); });
            break;
        }
        }
    }
    show_usage();
    for (auto& t : setup_.themes) {
        std::string from = t.plugin;
        if (const plugins::Plugin* pl = setup_.loader->find(t.plugin); pl && pl->info && *pl->info->display_name)
            from = pl->info->display_name;
        Page::RowId r = p.row(widen(t.name), L"A theme from " + widen(from) + L". Pick it on Subtitles", -1, 0xE790);
        p.add_text(r, L"Theme");
        p.add_link(r, [this] { setup_.go(page_id::SUBTITLES); });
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

void PluginsPage::show_usage() {
    for (auto& [name, text] : usage_) {
        SetWindowTextW(text, usage_text(setup_.in_use && setup_.in_use(name)));
        InvalidateRect(text, nullptr, TRUE);
    }
}

void PluginsPage::refresh(const std::vector<outputs::Router::Row>& rows) {
    show_usage();  // Find speech by, or the engine, may have changed since
    for (auto& o : outputs_)
        for (auto& row : rows) {
            if (row.name != o.name) continue;
            view_.set_on(o.toggle, row.running);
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
    if (name.rfind("theme:", 0) == 0) return page_id::SUBTITLES;
    const plugins::Plugin* pl = setup_.loader->find(name);
    if (!pl || !pl->info) return "";
    switch (pl->info->kind) {
    case plugins::Kind::Engine:
        return page_id::SPEECH_MODEL;
    case plugins::Kind::Detector:
    case plugins::Kind::Denoiser:
    case plugins::Kind::Output:
    case plugins::Kind::Translator:
        break;
    }
    return setup_.page_of ? setup_.page_of(name) : "";
}

}  // namespace rty::app
