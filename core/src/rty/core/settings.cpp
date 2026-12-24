/// @file
/// Implementation of rty/core/settings.h.
/// @ingroup core_system
#include "rty/core/settings.h"
#include <windows.h>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include "rty/core/utf8.h"
#include "ini.h"

namespace rty::settings {

bool valid_key(const std::string& key) {
    auto blank = [](char c) { return std::isspace((unsigned char)c) != 0; };
    return !key.empty() && key.find_first_of("=:\n\r") == std::string::npos && !blank(key.front()) &&
           !blank(key.back()) && key.front() != '[' && key.front() != ';' && key.front() != '#';
}

/// A value as settings.ini keeps it: if it wouldn't survive as it is (leading or trailing blanks of any kind, which
/// inih strips; a leading quote; a line break), in quotes, with backslashes, quotes and line breaks escaped (`\\`,
/// `\"`, `\n`, `\r`).
/// @param v The value.
/// @return The value as written.
static std::string quote(const std::string& v) {
    auto blank = [](char c) { return std::isspace((unsigned char)c) != 0; };
    bool plain = v.empty() || (!blank(v.front()) && !blank(v.back()) && v.front() != '"' &&
                               v.find_first_of("\n\r") == std::string::npos);
    if (plain) return v;
    std::string out = "\"";
    for (char c : v) {
        if (c == '"' || c == '\\')
            out += '\\', out += c;
        else if (c == '\n')
            out += "\\n";
        else if (c == '\r')
            out += "\\r";
        else
            out += c;
    }
    return out + '"';
}

/// The reverse of quote().
/// @param v A value as read from settings.ini.
/// @return The value.
static std::string unquote(const std::string& v) {
    if (v.size() < 2 || v.front() != '"' || v.back() != '"') return v;
    std::string out;
    for (size_t i = 1; i + 1 < v.size(); ++i) {
        if (v[i] != '\\' || i + 2 >= v.size()) {
            out += v[i];
            continue;
        }
        char c = v[++i];
        out += c == 'n' ? '\n' : c == 'r' ? '\r' : c;
    }
    return out;
}

/// inih's callback: keeps one value.
/// @param user The Ini being read.
/// @param section The value's section.
/// @param key Its key.
/// @param value The value, still quoted.
/// @return 1: go on.
static int on_value(void* user, const char* section, const char* key, const char* value) {
    ((Ini*)user)->set(section, key, unquote(value));
    return 1;
}

bool Ini::parse(const std::string& text, std::string& why) {
    sections_.clear();
    int line = ini_parse_string(text.c_str(), on_value, this);
    if (line != 0) return why = "can't read line " + std::to_string(line), false;
    return true;
}

bool Ini::load(const std::wstring& path, std::string& why) {
    sections_.clear();
    FILE* f = _wfopen(path.c_str(), L"rb");
    if (!f) return true;  // not saved yet
    int line = ini_parse_file(f, on_value, this);
    fclose(f);
    if (line != 0) return why = "can't read line " + std::to_string(line) + " of " + narrow(path), false;
    return true;
}

std::string Ini::text() const {
    std::string out;
    for (auto& [section, keys] : sections_) {
        out += (out.empty() ? "[" : "\n[") + section + "]\n";
        for (auto& [k, v] : keys) out += k + "=" + quote(v) + "\n";
    }
    return out;
}

bool Ini::save(const std::wstring& path, std::string& why) const {
    std::filesystem::path dir = std::filesystem::path(path).parent_path();
    std::error_code ec;
    if (!std::filesystem::create_directories(dir, ec) && ec) return why = "can't make the folder " + narrow(dir), false;
    std::wstring temp = path + L".tmp";
    FILE* f = _wfopen(temp.c_str(), L"wb");
    if (!f) return why = "can't write " + narrow(temp), false;
    std::string t = text();
    bool ok = fwrite(t.data(), 1, t.size(), f) == t.size();
    ok = fclose(f) == 0 && ok;
    // Written whole first, so a crash mid-save leaves the old file.
    if (!ok || !MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        std::filesystem::remove(temp, ec);
        return why = "can't save " + narrow(path), false;
    }
    return true;
}

bool Ini::get(const std::string& section, const std::string& key, std::string& out) const {
    for (auto& [s, keys] : sections_)
        if (s == section)
            for (auto& [k, v] : keys)
                if (k == key) return out = v, true;
    return false;
}

void Ini::set(const std::string& section, const std::string& key, const std::string& value) {
    for (auto& [s, keys] : sections_) {
        if (s != section) continue;
        for (auto& [k, v] : keys)
            if (k == key) return void(v = value);
        keys.push_back({key, value});
        return;
    }
    sections_.push_back({section, {{key, value}}});
}

std::vector<std::pair<std::string, std::string>> Ini::section(const std::string& section) const {
    for (auto& [s, keys] : sections_)
        if (s == section) return keys;
    return {};
}

Store::Store(std::wstring path, const logging::Logger& parent) : path_(std::move(path)), log_("Settings", parent) {
    std::string why;
    // inih goes on past a bad line: the others are kept and used.
    if (!ini_.load(path_, why)) {
        damaged_ = true;
        LOG_WARN(log_, "%s: that line is left out; the file is kept as %s.bad before it is next saved", why.c_str(),
                 narrow(path_).c_str());
    }
}

std::string Store::get(const std::string& section, const std::string& key, const std::string& fallback) const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::string v;
    return ini_.get(section, key, v) ? v : fallback;
}

bool Store::has(const std::string& section, const std::string& key) const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::string v;
    return ini_.get(section, key, v);
}

void Store::set(const std::string& section, const std::string& key, const std::string& value) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::string old, why;
    if (!valid_key(key)) {
        LOG_WARN(log_, "[%s] \"%s\" isn't a key settings.ini can keep: not saved", section.c_str(), key.c_str());
        return;
    }
    if (ini_.get(section, key, old) && old == value) return;
    if (damaged_) {  // what couldn't be read stays in the copy
        damaged_ = false;
        if (!CopyFileW(path_.c_str(), (path_ + L".bad").c_str(), FALSE))
            LOG_WARN(log_, "can't copy %s to .bad", narrow(path_).c_str());
    }
    ini_.set(section, key, value);
    // shortcut: rewrites the whole file per change; fine for a few dozen keys, batch it if pages grow large.
    if (!ini_.save(path_, why)) LOG_WARN(log_, "%s", why.c_str());
}

}  // namespace rty::settings
