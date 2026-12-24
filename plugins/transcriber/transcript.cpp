/// @file
/// Implementation of transcript.h.
/// @ingroup plugin_transcriber
#include "transcript.h"
#include <windows.h>
#include <algorithm>
#include <climits>
#include <cstdio>
#include <filesystem>
#include <inja/inja.hpp>
#include <nlohmann/json.hpp>
#include <set>
#include "miniz.h"
#include "rty/core/utf8.h"

namespace rty::transcriber {

/// A result's text as one cue line: line breaks become spaces, ends trimmed.
/// @param s UTF-8.
/// @return One line.
static std::string one_line(std::string s) {
    std::replace(s.begin(), s.end(), '\n', ' ');
    std::replace(s.begin(), s.end(), '\r', ' ');
    size_t a = s.find_first_not_of(' '), b = s.find_last_not_of(' ');
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}

void Transcript::start(int64_t now_ms) {
    start_ = now_ms;
    last_stream_ms_ = last_end_ms_ = -1;
    cues_.clear();
}

bool Transcript::on_result(const models::Result& r, int64_t now_ms) {
    if (r.flags & models::RESULT_RESTART) last_stream_ms_ = last_end_ms_ = -1;  // the next one is placed by the clock
    if (!(r.flags & models::RESULT_FINAL)) return false;
    std::string line = one_line(narrow(widen(r.text)));  // valid UTF-8: whisper.cpp may cut a letter in two
    if (line.empty()) return false;
    // The first, or the stream started over (listening restarted, #226): placed by the clock. RESULT_RESTART says so;
    // without it (IPC `result`, an older app), each clip of a stream starts no earlier and ends later than the one
    // before, and IPC `result` has no times, so only the start rule applies.
    const bool timed = r.end_ms > r.start_ms;
    if (last_stream_ms_ < 0 || r.start_ms < last_stream_ms_ || (timed && r.end_ms <= last_end_ms_))
        offset_ = now_ms - start_ - r.end_ms;
    last_stream_ms_ = r.start_ms;
    last_end_ms_ = r.end_ms;
    Cue c{r.start_ms + offset_, r.end_ms + offset_, line, r.language, r.confidence};
    // Clips overlap, cues don't; and a clip already going when recording started counts from 0.
    c.start_ms = std::max<int64_t>(c.start_ms, cues_.empty() ? 0 : cues_.back().end_ms);
    c.end_ms = std::max(c.end_ms, c.start_ms);
    cues_.push_back(c);
    return true;
}

/// @name Windows' own ICU (icu.dll), which knows where sentences end and lines may break in every language.
/// MinGW has no header for it, and Windows 10 before 1903 no such file: loaded when first used.
/// @{
struct UBreakIterator;  ///< a walk through a text's breaks
/// Which breaks (UBreakIteratorType).
enum BreakType {
    BREAK_LINE = 2,      ///< where a line may break
    BREAK_SENTENCE = 3,  ///< where a sentence ends
};
/// The three functions used of it; null without icu.dll.
struct Icu {
    HMODULE dll = LoadLibraryExW(L"icu.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);  ///< null if there is none
    /// Starts a walk (ubrk_open).
    UBreakIterator* (*open)(int type, const char* locale, const wchar_t* text, int32_t size, int* error) = nullptr;
    int32_t (*next)(UBreakIterator*) = nullptr;  ///< the next break, -1 after the last (ubrk_next)
    void (*close)(UBreakIterator*) = nullptr;    ///< ends the walk (ubrk_close)
    /// Loads them.
    Icu() {
        if (!dll) return;
        open = (decltype(open))(void*)GetProcAddress(dll, "ubrk_open");
        next = (decltype(next))(void*)GetProcAddress(dll, "ubrk_next");
        close = (decltype(close))(void*)GetProcAddress(dll, "ubrk_close");
    }
};
/// @}

/// A text's breaks as ICU sees them.
/// @param s The text.
/// @param type Which breaks.
/// @return Their places, the text's end last; empty if ICU is missing.
static std::vector<size_t> breaks(const std::wstring& s, BreakType type) {
    static const Icu icu;
    std::vector<size_t> out;
    if (!icu.open || !icu.next || !icu.close) return out;
    int error = 0;
    UBreakIterator* it = icu.open(type, "", s.data(), (int32_t)s.size(), &error);
    if (!it) return out;
    for (int32_t at; (at = icu.next(it)) != -1;) out.push_back(at);
    icu.close(it);
    return out;
}

/// If c is in set.
/// @param c The character.
/// @param set The characters.
/// @return True if it is.
static bool in(wchar_t c, const wchar_t* set) { return c && wcschr(set, c); }

/// If a sentence can't end where ICU ended one: after an abbreviation, an initial or a German date's day ("3. Mai"), or
/// before a small letter ("Go!" he said). In doubt it goes on: a line that is too long is cut anyway.
/// @param s The text.
/// @param at The place, after the spaces.
/// @return True if the sentence goes on.
static bool goes_on(const std::wstring& s, size_t at) {
    if (at < s.size() && IsCharLowerW(s[at])) return true;
    size_t end = at;
    while (end && s[end - 1] == L' ') --end;
    if (!end || s[end - 1] != L'.') return false;
    size_t from = --end;
    while (from && !in(s[from - 1], L" (\"'“‘«¿¡-")) --from;
    std::wstring word = s.substr(from, end - from);
    if (word.empty() || word.back() == L'.') return false;  // "..."
    if (word.find_first_not_of(L"0123456789.,") == std::wstring::npos)
        return word.size() <= 2;                                                 // not after 3.5 or 1990
    if (word.size() == 1 || word.find(L'.') != std::wstring::npos) return true;  // J. or U.S.
    static const std::set<std::wstring> ABBREVIATIONS = {
        L"Mr",  L"Mrs", L"Ms",  L"Dr",  L"Prof", L"St",   L"Jr",  L"Sr",  L"vs", L"Mt", L"Gen", L"Col", L"Capt", L"Lt",
        L"Sgt", L"Rev", L"Gov", L"Sen", L"Mme",  L"Mlle", L"Sra", L"Dra", L"Hr", L"Fr", L"Nr",  L"bzw", L"ca"};
    return ABBREVIATIONS.count(word) > 0;
}

/// Reading rules for subtitles, as the big streaming services have them: two lines of 42 letters, or of 16 or 17
/// Chinese, Japanese or Korean characters, shown for 5/6 of a second or longer.
static const int NARROW = 2, WIDE = 5;  ///< a letter's and a wide character's width; also their share of the time
static const int MAX_WIDTH = 2 * 42 * NARROW;  ///< of a line of the file
static const int64_t MIN_MS = 833;             ///< a line's shortest time

/// How wide a piece of text is, without the spaces at its end.
/// @param s The text.
/// @param from The piece's start.
/// @param to Its end.
/// @return Its width, a letter being NARROW.
static int width(const std::wstring& s, size_t from, size_t to) {
    while (to > from && s[to - 1] == L' ') --to;
    int w = 0;
    for (size_t i = from; i < to; ++i) {
        wchar_t c = s[i];
        bool wide = (c >= 0x2E80 && c <= 0x9FFF) || (c >= 0xAC00 && c <= 0xD7A3) || (c >= 0xF900 && c <= 0xFAFF) ||
                    (c >= 0xFF01 && c <= 0xFF60);
        w += wide ? WIDE : NARROW;
    }
    return w;
}

/// Cuts a sentence that is too long into lines of about the same width, best after a comma, else at a space, else where
/// the language breaks a line (Chinese, Japanese and Thai have no spaces).
/// @param s The text.
/// @param from The sentence's start.
/// @param to Its end.
/// @param places Where s may break a line.
/// @param ends Gets the end of each line.
static void cut(const std::wstring& s, size_t from, size_t to, const std::vector<size_t>& places,
                std::vector<size_t>& ends) {
    for (int w; (w = width(s, from, to)) > MAX_WIDTH;) {
        int goal = w / ((w + MAX_WIDTH - 1) / MAX_WIDTH), best_cost = INT_MAX;
        size_t best = 0;
        for (size_t at : places) {
            if (at <= from) continue;
            if (at >= to) break;
            int here = width(s, from, at);
            if (here > MAX_WIDTH && best) break;  // a single word may be longer: it stays whole
            bool space = s[at - 1] == L' ';
            bool comma = in(s[at - (space && at > 1 ? 2 : 1)], L",;:،؛、，；：");
            int cost = std::abs(here - goal) + (comma ? 0 : space ? goal / 3 : goal);
            if (cost < best_cost) best_cost = cost, best = at;
        }
        if (!best) break;
        ends.push_back(best);
        from = best;
    }
    ends.push_back(to);
}

std::vector<Cue> split_sentences(const std::vector<Cue>& cues) {
    std::vector<Cue> out;
    for (auto& c : cues) {
        std::wstring s = widen(c.text);
        std::vector<size_t> places = breaks(s, BREAK_LINE), ends;
        size_t from = 0;
        for (size_t at : breaks(s, BREAK_SENTENCE)) {
            while (at < s.size() && at > from + 1 && in(s[at - 1], L"「『（【《")) --at;  // it opens the next one
            if (at < s.size() && goes_on(s, at)) continue;
            cut(s, from, at, places, ends);
            from = at;
        }
        int64_t total = 0, before = 0, ms = c.end_ms - c.start_ms;
        std::vector<std::pair<size_t, size_t>> lines;
        from = 0;
        for (size_t end : ends) {
            auto brief = [&](size_t a, size_t b) { return width(s, a, b) * ms < MIN_MS * width(s, 0, s.size()); };
            if (!lines.empty() && width(s, lines.back().first, end) <= MAX_WIDTH &&
                (brief(from, end) || brief(lines.back().first, from)))
                lines.back().second = end;
            else
                lines.push_back({from, end});
            from = end;
        }
        if (lines.size() < 2) {
            out.push_back(c);
            continue;
        }
        for (auto [a, b] : lines) total += width(s, a, b);
        for (auto [a, b] : lines) {
            Cue line = c;
            line.text = one_line(narrow(s.substr(a, b - a)));
            line.start_ms = c.start_ms + ms * before / total;
            before += width(s, a, b);
            line.end_ms = c.start_ms + ms * before / total;
            out.push_back(line);
        }
    }
    return out;
}

std::string Transcript::cut(int64_t now_ms) {
    const int64_t at = now_ms - start_;
    if (cues_.empty() || cues_.back().end_ms <= at) return "";
    Cue& c = cues_.back();
    size_t keep = 0;
    int64_t end = 0;
    for (auto& line : split_sentences({c})) {
        if (line.start_ms >= at) break;
        keep = c.text.find(line.text, keep) + line.text.size();
        end = line.end_ms;
    }
    std::string rest = one_line(c.text.substr(keep));
    c.text.resize(keep);
    c.end_ms = end;
    if (!keep) cues_.pop_back();
    return rest;
}

std::string timestamp(int64_t ms, char decimal) {
    char out[32];
    snprintf(out, sizeof out, "%02lld:%02lld:%02lld%c%03lld", (long long)(ms / 3600000), (long long)(ms / 60000 % 60),
             (long long)(ms / 1000 % 60), decimal, (long long)(ms % 1000));
    return out;
}

std::string srt(const std::vector<Cue>& cues) {
    std::string out;
    for (size_t i = 0; i < cues.size(); ++i)
        out += std::to_string(i + 1) + "\n" + timestamp(cues[i].start_ms, ',') + " --> " +
               timestamp(cues[i].end_ms, ',') + "\n" + cues[i].text + "\n\n";
    return out;
}

std::string vtt(const std::vector<Cue>& cues) {
    std::string out = "WEBVTT\n\n";
    for (auto& c : cues) {
        std::string t;  // < starts a tag and & a reference (#227); > escaped, "-->" can't end the cue's timing
        for (char ch : c.text) t += ch == '&' ? "&amp;" : ch == '<' ? "&lt;" : ch == '>' ? "&gt;" : std::string(1, ch);
        out += timestamp(c.start_ms, '.') + " --> " + timestamp(c.end_ms, '.') + "\n" + t + "\n\n";
    }
    return out;
}

std::string text(const std::vector<Cue>& cues) {
    std::string out;
    for (auto& c : cues) out += c.text + "\n";
    return out;
}

std::string jsonl(const std::vector<Cue>& cues) {
    std::string out;
    for (auto& c : cues) {
        nlohmann::json j = {{"start_ms", c.start_ms}, {"end_ms", c.end_ms}, {"text", c.text}};
        if (!c.language.empty()) j["language"] = c.language;
        if (c.confidence >= 0) j["confidence"] = c.confidence;
        out += j.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace) + "\n";  // bad UTF-8 never throws
    }
    return out;
}

/// A time as ASS writes it.
/// @param ms Milliseconds, 0 or more.
/// @return `H:MM:SS.cc` (centiseconds).
static std::string ass_time(int64_t ms) {
    char out[32];
    snprintf(out, sizeof out, "%lld:%02lld:%02lld.%02lld", (long long)(ms / 3600000), (long long)(ms / 60000 % 60),
             (long long)(ms / 1000 % 60), (long long)(ms % 1000 / 10));
    return out;
}

std::string ass(const std::vector<Cue>& cues) {
    std::string out =
        "[Script Info]\nScriptType: v4.00+\nPlayResX: 1920\nPlayResY: 1080\n\n"
        "[V4+ Styles]\nFormat: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, "
        "Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, "
        "MarginL, MarginR, MarginV, Encoding\n"
        "Style: Default,Arial,56,&H00FFFFFF,&H00FFFFFF,&H00000000,&H80000000,0,0,0,0,100,100,0,0,1,3,0,2,60,60,50,1\n\n"
        "[Events]\nFormat: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\n";
    for (auto& c : cues) {
        std::string t = c.text;
        std::replace(t.begin(), t.end(), '{', '(');  // braces hold ASS override tags: would hide the text
        std::replace(t.begin(), t.end(), '}', ')');
        out += "Dialogue: 0," + ass_time(c.start_ms) + "," + ass_time(c.end_ms) + ",Default,,0,0,0,," + t + "\n";
    }
    return out;
}

std::string rst(const std::vector<Cue>& cues, const std::string& title) {
    // UTF-8 bytes are never fewer than the title's columns (CJK: 3 bytes, 2 columns); RST allows a longer underline
    std::string out = title + "\n" + std::string(title.size(), '=') + "\n\n";
    for (auto& c : cues) {
        std::string t;
        for (char ch : c.text) {
            if (std::string("\\*`_|").find(ch) != std::string::npos) t += '\\';  // RST markup, shown as is
            t += ch;
        }
        out += "``" + timestamp(c.start_ms, ',').substr(0, 8) + "`` " + t + "\n\n";
    }
    return out;
}

/// Text escaped for XML.
/// @param s UTF-8.
/// @return With & < > " escaped.
static std::string xml(const std::string& s) {
    std::string out;
    for (char ch : s) {
        if (ch == '&')
            out += "&amp;";
        else if (ch == '<')
            out += "&lt;";
        else if (ch == '>')
            out += "&gt;";
        else if (ch == '"')
            out += "&quot;";
        else
            out += ch;
    }
    return out;
}

std::string docx(const std::vector<Cue>& cues, const std::string& title) {
    // The three parts Word needs at least: the content types, the package's relationships, and the document.
    const char* types =
        R"(<?xml version="1.0" encoding="UTF-8" standalone="yes"?>)"
        R"(<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">)"
        R"(<Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>)"
        R"(<Default Extension="xml" ContentType="application/xml"/>)"
        R"(<Override PartName="/word/document.xml" )"
        R"(ContentType="application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml"/></Types>)";
    const char* rels = R"(<?xml version="1.0" encoding="UTF-8" standalone="yes"?>)"
                       R"(<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">)"
                       R"(<Relationship Id="rId1" )"
                       R"(Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument" )"
                       R"(Target="word/document.xml"/></Relationships>)";
    std::string doc = R"(<?xml version="1.0" encoding="UTF-8" standalone="yes"?>)"
                      R"(<w:document xmlns:w="http://schemas.openxmlformats.org/wordprocessingml/2006/main"><w:body>)"
                      R"(<w:p><w:r><w:rPr><w:b/><w:sz w:val="32"/></w:rPr><w:t xml:space="preserve">)" +
                      xml(title) + "</w:t></w:r></w:p>";
    for (auto& c : cues)
        doc += R"(<w:p><w:r><w:rPr><w:color w:val="808080"/></w:rPr><w:t xml:space="preserve">)" +
               timestamp(c.start_ms, ',').substr(0, 8) + R"( </w:t></w:r><w:r><w:t xml:space="preserve">)" +
               xml(c.text) + "</w:t></w:r></w:p>";
    doc += "</w:body></w:document>";

    mz_zip_archive zip{};
    if (!mz_zip_writer_init_heap(&zip, 0, 0)) return "";
    bool ok = mz_zip_writer_add_mem(&zip, "[Content_Types].xml", types, strlen(types), MZ_DEFAULT_COMPRESSION) &&
              mz_zip_writer_add_mem(&zip, "_rels/.rels", rels, strlen(rels), MZ_DEFAULT_COMPRESSION) &&
              mz_zip_writer_add_mem(&zip, "word/document.xml", doc.data(), doc.size(), MZ_DEFAULT_COMPRESSION);
    void* data = nullptr;
    size_t size = 0;
    ok = ok && mz_zip_writer_finalize_heap_archive(&zip, &data, &size);
    std::string out = ok ? std::string((const char*)data, size) : "";
    mz_zip_writer_end(&zip);  // frees data too
    return out;
}

std::string render_template(const std::vector<Cue>& cues, const std::string& title, const std::string& tmpl,
                            std::string& error) {
    nlohmann::json data = {{"title", title}, {"cues", nlohmann::json::array()}};
    for (auto& c : cues)
        data["cues"].push_back({{"start", timestamp(c.start_ms, ',')},
                                {"end", timestamp(c.end_ms, ',')},
                                {"start_ms", c.start_ms},
                                {"end_ms", c.end_ms},
                                {"text", c.text},
                                {"language", c.language},
                                {"confidence", c.confidence}});
    try {
        inja::Environment env;
        env.set_search_included_templates_in_files(false);  // a template is one file; no reading others
        return env.render(tmpl, data);
    } catch (const std::exception& e) {
        error = e.what();
        return "";
    }
}

std::string template_extension(const std::string& path) {
    std::filesystem::path p = std::filesystem::u8path(path).filename();
    for (const char* engine : {".inja", ".jinja", ".j2"})
        if (p.extension() == engine) p = p.stem();
    std::string ext = p.extension().u8string();
    if (ext.empty()) ext = ".txt";
    for (const char* taken : FILE_EXTENSIONS)
        if (ext == taken) return ".template" + ext;
    return ext;
}

}  // namespace rty::transcriber
