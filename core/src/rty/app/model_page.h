#pragma once
/// @file
/// The Speech model page (issue #79): the models as radio cards, each with what it costs (a download, graphics
/// memory), and a link to the engine's own settings. A view over the "input" page's model field.
/// @ingroup app
#include <windows.h>
#include <functional>
#include <string>
#include <vector>
#include "rty/app/controls.h"
#include "rty/app/plugin_page.h"

namespace rty::app {

/// @addtogroup app
/// @{

/// A model as the Speech model page shows it.
struct ModelCard {
    std::string value;    ///< the "input" page's model choice it stands for
    std::wstring title;   ///< its name ("small-q5_1")
    std::wstring status;  ///< "✓ Downloaded", "Downloading…" or "181 MB download"
    std::wstring needs;   ///< "needs 0.9 GB of graphics memory", or "" when unknown
};

/// Speech model: built on the kit from the model cards and the "input" page.
class ModelPage {
public:
    /// The models now, in the order shown.
    using Cards = std::function<std::vector<ModelCard>()>;

    /// Makes the page (hidden).
    /// @param inst The app.
    /// @param parent The settings window.
    /// @param fonts The shell's fonts; must outlive the page.
    /// @param palette The colors.
    /// @param input The "input" page: its model field. Must outlive this page.
    /// @param cards The models, asked again on each refresh() for their status.
    /// @param engine The engine's settings page title ("Whisper speech model"), "" for none.
    /// @param go Shows a page of the settings window by its name.
    ModelPage(HINSTANCE inst, HWND parent, const Fonts& fonts, const Palette& palette, PluginPage& input, Cards cards,
              const std::wstring& engine, std::function<void(const std::string&)> go);
    ModelPage(const ModelPage&) = delete;
    ModelPage& operator=(const ModelPage&) = delete;

    /// The page's window.
    /// @return It.
    HWND hwnd() const { return view_.hwnd(); }
    /// Follows a theme change.
    /// @param palette The new colors.
    void set_palette(const Palette& palette) { view_.set_palette(palette); }
    /// Shows the picked model and each one's status now (a download finished).
    void refresh();
    /// The page's rows, for IPC and tests.
    /// @return Them, as Page::describe().
    std::vector<std::string> describe() const { return view_.describe(); }

private:
    /// A card's row and radio button.
    struct Card {
        std::string value;  ///< its model choice
        Page::RowId row;    ///< its row
        HWND radio;         ///< its radio button
    };

    Page view_;                ///< the page's window and rows
    PluginPage& input_;        ///< the model field
    Cards cards_;              ///< the models' status, asked on refresh
    std::vector<Card> shown_;  ///< the cards, in order
};

/// @}

}  // namespace rty::app
