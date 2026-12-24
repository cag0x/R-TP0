#include "rty/app/report.h"

#include <vector>

namespace rty::app::report {

/// The bug form's address; the fields follow as query parameters named by their ids.
static const char BASE[] = "https://github.com/cag0x/R-TP0/issues/new?template=bug.yml";
/// Where the settings start in Copy details' text.
static const char SETTINGS[] = "Settings:";
/// The line that replaces the settings cut for length.
static const char SHORTENED[] = "  (settings shortened)";

std::string encode(const std::string& text) {
    static const char hex[] = "0123456789ABCDEF";
    std::string out;
    for (unsigned char c : text) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' ||
            c == '.' || c == '~') {
            out += (char)c;
        } else {
            out += '%';
            out += hex[c >> 4];
            out += hex[c & 15];
        }
    }
    return out;
}

/// Text with `\r\n` (and a lone `\r`) as `\n`: shorter in the URL, and GitHub's form takes either.
/// @param text The text.
/// @return It, with `\n` line ends only.
static std::string unix_lines(const std::string& text) {
    std::string out;
    for (size_t i = 0; i < text.size(); ++i)
        if (text[i] != '\r')
            out += text[i];
        else if (i + 1 >= text.size() || text[i + 1] != '\n')
            out += '\n';
    return out;
}

/// Whether a byte starts a UTF-8 character (isn't a continuation byte).
/// @param c The byte.
/// @return True if it starts one.
static bool starts_char(char c) { return ((unsigned char)c & 0xC0) != 0x80; }

std::string title(const std::string& what) {
    std::string text = unix_lines(what), line;
    for (size_t at = 0; at <= text.size();) {
        size_t end = text.find('\n', at);
        if (end == std::string::npos) end = text.size();
        line = text.substr(at, end - at);
        size_t a = line.find_first_not_of(" \t"), b = line.find_last_not_of(" \t");
        line = a == std::string::npos ? "" : line.substr(a, b - a + 1);
        if (!line.empty()) break;
        at = end + 1;
    }
    size_t chars = 0, cut = std::string::npos;
    for (size_t i = 0; i < line.size(); ++i)
        if (starts_char(line[i]) && ++chars == 80) cut = i;  // the 80th character starts here
    if (chars <= 80) return line;
    return line.substr(0, cut) + "\xE2\x80\xA6";  // 79 characters and "…"
}

std::string url(const std::string& version, const std::string& what, const std::string& details, size_t max) {
    std::string w = unix_lines(what);
    std::vector<std::string> lines;  // the details, a line each
    std::string d = unix_lines(details);
    for (size_t at = 0; at < d.size();) {
        size_t end = d.find('\n', at);
        if (end == std::string::npos) end = d.size();
        lines.push_back(d.substr(at, end - at));
        at = end + 1;
    }
    auto join = [&] {
        std::string out;
        for (auto& l : lines) out += l + "\n";
        return out;
    };
    std::string head = std::string(BASE) + "&title=" + encode(title(what)) + "&version=" + encode(version);
    auto make = [&] { return head + "&what=" + encode(w) + "&details=" + encode(join()); };
    std::string out = make();
    if (out.size() <= max) return out;

    // Too long: the settings go first, from the end, but the "Settings:" line stays to say they were there.
    size_t first = lines.size();
    for (size_t i = 0; i < lines.size(); ++i)
        if (lines[i] == SETTINGS) first = i + 1;
    size_t over = out.size() - max, dropped = 0;
    size_t last = lines.size();
    while (last > first && dropped < over + encode(std::string(SHORTENED) + "\n").size()) {
        --last;
        dropped += encode(lines[last] + "\n").size();
    }
    if (last < lines.size()) {  // the settings are the details' last lines (the last warning goes on top)
        lines.resize(last);
        lines.push_back(SHORTENED);
    }
    out = make();
    if (out.size() <= max) return out;

    // Still too long: what went wrong is cut, a character at a time from the end.
    size_t need = out.size() - max, cut = 0;
    while (!w.empty() && cut < need) {
        size_t start = w.size() - 1;
        while (start > 0 && !starts_char(w[start])) --start;
        cut += encode(w.substr(start)).size();
        w.erase(start);
    }
    return make();
}

bool cut(const std::string& version, const std::string& what, const std::string& details, size_t max) {
    return url(version, what, details, max) != url(version, what, details, std::string::npos);
}

std::string text(const std::string& what, const std::string& details) {
    auto trimmed = [](const std::string& t) {  // no blank lines at the end: the headings keep one before them
        std::string out = unix_lines(t);
        while (!out.empty() && (out.back() == '\n' || out.back() == ' ')) out.pop_back();
        return out;
    };
    // No title line: pasted into an email it repeats the first sentence, and GitHub's title comes from the link.
    std::string out = "What went wrong:\n" + trimmed(what) + "\n\nDetails:\n" + trimmed(details) + "\n";
    std::string crlf;
    for (char c : out) crlf += c == '\n' ? std::string("\r\n") : std::string(1, c);
    return crlf;
}

}  // namespace rty::app::report
