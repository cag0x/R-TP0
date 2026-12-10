#pragma once
#include <mutex>
#include <string>
#include <utility>
#include <vector>
#include "rty/core/logging.h"

namespace rty::settings {

// An INI file's contents: [section] then key=value lines, UTF-8, kept in file order. Read with inih; values with
// spaces at either end, quotes or line breaks are written quoted ("...", with \" \\ \n) so they come back as they were.
// Comments in a hand-edited file are not kept when it is saved again.
class Ini {
public:
    bool parse(const std::string& text, std::string& why);
    bool load(const std::wstring& path, std::string& why);  // a missing file is fine: empty
    std::string text() const;
    bool save(const std::wstring& path, std::string& why) const;  // a temp file, then replaces it; creates folders

    bool get(const std::string& section, const std::string& key, std::string& out) const;
    void set(const std::string& section, const std::string& key, const std::string& value);

private:
    using Section = std::pair<std::string, std::vector<std::pair<std::string, std::string>>>;
    std::vector<Section> sections_;
};

// A settings file in use: loaded once, saved after every change. Thread-safe.
class Store {
public:
    Store(std::wstring path, const logging::Logger& parent);
    std::string get(const std::string& section, const std::string& key, const std::string& fallback) const;
    bool has(const std::string& section, const std::string& key) const;
    void set(const std::string& section, const std::string& key, const std::string& value);  // logs if it can't save
    const std::wstring& path() const { return path_; }

private:
    std::wstring path_;
    logging::Logger log_;
    mutable std::mutex mutex_;
    Ini ini_;
};

}  // namespace rty::settings
