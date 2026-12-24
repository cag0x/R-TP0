#pragma once
/// @file
/// settings.ini: an INI file read and written as it was, and the thread-safe store the app keeps its settings in.
#include <mutex>
#include <string>
#include <utility>
#include <vector>
#include "rty/core/logging.h"

namespace rty::settings {

/// @addtogroup core_system
/// @{

/// Whether a key can be written to an INI file and read back as itself: not empty, no `=`, `:` or line break, no
/// blank at either end, and not starting with `[`, `;` or `#`, which inih reads as a section or a comment.
/// @param key The key.
/// @return True if it can.
bool valid_key(const std::string& key);

/// An INI file's contents: [section] then key=value lines, UTF-8, kept in file order. Read with inih; values with
/// spaces at either end, quotes or line breaks are written quoted, with escapes, so they come back as they were.
/// Comments in a hand-edited file are not kept when it is saved again.
class Ini {
public:
    /// Reads an INI file's text, adding to what's there.
    /// @param text The text.
    /// @param why What's wrong with it, when it can't be read.
    /// @return False if it isn't valid INI.
    bool parse(const std::string& text, std::string& why);
    /// Reads a file with parse(). A missing file is fine: nothing is added.
    /// @param path The file.
    /// @param why What went wrong, on failure.
    /// @return False if it exists but can't be read or parsed.
    bool load(const std::wstring& path, std::string& why);
    /// The contents as an INI file's text.
    /// @return The text, sections and keys in file order.
    std::string text() const;
    /// Writes text() to a temp file, then replaces path with it; makes the folders.
    /// @param path The file.
    /// @param why What went wrong, on failure.
    /// @return True if it was saved.
    bool save(const std::wstring& path, std::string& why) const;

    /// One value.
    /// @param section Its section.
    /// @param key Its key.
    /// @param out Gets the value, if it's there.
    /// @return True if it's there.
    bool get(const std::string& section, const std::string& key, std::string& out) const;
    /// Sets one value, adding the section and key at the end if they're new.
    /// @param section Its section.
    /// @param key Its key.
    /// @param value The value.
    void set(const std::string& section, const std::string& key, const std::string& value);
    /// A section's keys and values.
    /// @param section Its name.
    /// @return Its keys and values in file order; empty if there's no such section.
    std::vector<std::pair<std::string, std::string>> section(const std::string& section) const;

private:
    /// A section's name and its keys and values, in file order.
    using Section = std::pair<std::string, std::vector<std::pair<std::string, std::string>>>;
    std::vector<Section> sections_;  ///< in file order
};

/// A settings file in use: loaded once, saved after every change. Thread-safe.
class Store {
public:
    /// Loads the file; a file that can't be read is logged, and the store starts empty.
    /// @param path The file.
    /// @param parent The logger the store's logger is derived from.
    Store(std::wstring path, const logging::Logger& parent);
    /// One value.
    /// @param section Its section.
    /// @param key Its key.
    /// @param fallback What to return if it isn't set.
    /// @return The value, or fallback.
    std::string get(const std::string& section, const std::string& key, const std::string& fallback) const;
    /// Whether a value is set.
    /// @param section Its section.
    /// @param key Its key.
    /// @return True if it's set.
    bool has(const std::string& section, const std::string& key) const;
    /// Sets one value and saves the file; logs if it can't save. A key that isn't valid_key() is logged and not set.
    /// Before the first save of a file that couldn't be read whole, the file is copied to `<file>.bad`, so that what
    /// couldn't be read isn't lost.
    /// @param section Its section.
    /// @param key Its key.
    /// @param value The value.
    void set(const std::string& section, const std::string& key, const std::string& value);
    /// The file.
    /// @return Its full path.
    const std::wstring& path() const { return path_; }

private:
    std::wstring path_;         ///< the file
    bool damaged_ = false;      ///< the file had lines that couldn't be read, and isn't copied to `.bad` yet
    logging::Logger log_;       ///< the store's logger
    mutable std::mutex mutex_;  ///< guards ini_
    Ini ini_;                   ///< the file's contents
};

/// @}

}  // namespace rty::settings
