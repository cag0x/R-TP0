#pragma once
/// @file
/// Find a setting (issue #79, SPEC section 1a): what the search box at the top of the navigation matches. Pure
/// matching over a list of what the pages show, so it's tested without a window; the settings window gathers the list
/// and shows the hits.
#include <functional>
#include <string>
#include <vector>

namespace rty::app::find {

/// @addtogroup app
/// @{

/// Something a user can find: a page, or a row on it.
struct Item {
    std::wstring page;                  ///< the page's title as the navigation names it ("Plugins › VRChat chatbox")
    std::wstring group;                 ///< the row's group heading, or ""
    std::wstring label;                 ///< the row's name; "" for the page itself
    std::wstring description;           ///< the row's description, or ""
    std::vector<std::wstring> choices;  ///< a drop-down's or cards' choices ("Japanese"), searched too
    bool advanced = false;              ///< shown only with "Show advanced settings"
    int page_index = 0;                 ///< which page, for whoever opens it
    int row = -1;                       ///< which row on it; -1 for the page itself
    std::vector<std::string> path;      ///< the IDs of the page's path ("subtitles", "vrchat chatbox")
    std::string id;                     ///< the row's ID, or ""; for a page and for a row standing for it: its ID
};

/// One result, as the list shows it: the setting's name over where it is.
struct Hit {
    size_t item = 0;     ///< its place in the items searched
    std::wstring name;   ///< "Sound", or a choice: "Microphone (AT2020USB-XP)"
    std::wstring place;  ///< "Home › What to listen to", "… · advanced"; after an everyday word "\"mic\" · Home › …"
};

/// Whether a word of a text starts with what's typed: case and accents don't matter ("vrc" in "VRChat chatbox",
/// "lang" in "Langue", "japo" in "Japonés").
/// @param text The text.
/// @param typed What's typed: one word.
/// @return True if a word of the text starts with it.
bool word_starts(const std::wstring& text, const std::wstring& typed);

/// The items matching what's typed, best first: every typed word must start a word of the item's page, group, name
/// or description, or of one of its choices (the first such choice is a hit of its own). Everyday words ("mic",
/// "hotkey", "GPU") also find the setting they mean. Fewer than two letters find nothing.
/// @param items What can be found.
/// @param typed What's in the box.
/// @param most At most this many hits.
/// @return The hits.
std::vector<Hit> search(const std::vector<Item>& items, const std::wstring& typed, size_t most = 8);

/// A place cut in the middle so that it fits, keeping its first part and as much of its end as fits: the group the
/// row is in says the most ("Subtitles › … › Box behind the text").
/// @param place A hit's place, its parts between " › ".
/// @param fits Whether a text fits the width it gets.
/// @return @p place if it fits, else the first cut that fits, else the shortest one (its end is cut when drawn).
std::wstring shorten(const std::wstring& place, const std::function<bool(const std::wstring&)>& fits);

/// @}

}  // namespace rty::app::find
