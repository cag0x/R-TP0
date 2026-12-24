#pragma once
/// @file
/// Speech model's model cards (issue #79): the engine's catalog as radio cards, each with what it costs (a download,
/// graphics memory). They go on the engine's own settings page, which the navigation calls Speech model, above its
/// fields; the models without a title go under "Show advanced settings" as More models.
/// @ingroup app
#include <windows.h>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
#include "rty/app/controls.h"
#include "rty/app/plugin_page.h"

namespace rty::app {

/// @addtogroup app
/// @{

/// A size as Explorer shows it, in 1024-based units: "181 MB", "1.0 GB". Every size the app shows goes through it.
/// @param bytes The size.
/// @return Its text.
std::wstring size_text(uint64_t bytes);

/// A model of the engine's catalog, as its card shows it.
struct ModelCard {
    std::string name;          ///< its catalog name ("small-q5_1")
    std::wstring title;        ///< its name for users ("Balanced"), or "" for one of More models
    std::wstring description;  ///< the line under the title, or ""
    bool recommended = false;  ///< the one to pick when unsure
};

/// What the cards ask the app.
struct ModelSource {
    /// A model's status and cost now: "181 MB download · needs 460 MB of graphics memory", "✓ Downloaded · ...".
    std::function<std::wstring(const std::string& name)> status;
    /// The "input" page's Model choice for a model: what picking its card sets.
    std::function<std::string(const std::string& name)> choice;
    /// What the picked model still needs: its download's size ("181 MB") while it isn't on this PC, else "".
    std::function<std::wstring()> to_download;
};

/// The model cards, on a page that someone else owns.
class ModelCards {
public:
    /// Remembers the models; add() puts them on a page.
    /// @param models The engine's catalog, in its order.
    /// @param source The app's side.
    /// @param input Finds the "input" page (it may come after the cards), or nullptr while there's none.
    ModelCards(std::vector<ModelCard> models, ModelSource source, std::function<PluginPage*()> input);

    /// Adds the cards to a page: call with false before the page's own fields, with true before its advanced ones.
    /// @param view The page.
    /// @param advanced False: the titled models; true: More models.
    void add(Page& view, bool advanced);
    /// Whether some models have no title, so More models has cards.
    /// @return True if so.
    bool has_more() const;
    /// Shows the picked model and each one's status now.
    void refresh();

private:
    /// A card on the page.
    struct Shown {
        const ModelCard* model;  ///< its model
        Page::RowId row;         ///< its row
        HWND radio;              ///< its radio button
    };
    /// A card's description: its line, then its status.
    /// @param m The model.
    /// @return The text.
    std::wstring describe(const ModelCard& m) const;

    std::vector<ModelCard> models_;       ///< the catalog
    ModelSource source_;                  ///< the app's side
    std::function<PluginPage*()> input_;  ///< finds the "input" page
    Page* view_ = nullptr;                ///< the page they're on
    std::vector<Shown> shown_;            ///< the cards, in order
};

/// @}

}  // namespace rty::app
