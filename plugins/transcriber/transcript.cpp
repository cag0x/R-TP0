/// @file
/// Implementation of transcript.h.
/// @ingroup plugin_transcriber
#include "transcript.h"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <inja/inja.hpp>
#include <nlohmann/json.hpp>
#include "miniz.h"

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
    last_stream_ms_ = -1;
    cues_.clear();
}

bool Transcript::on_result(const models::Result& r, int64_t now_ms) {
    if (!(r.flags & models::RESULT_FINAL)) return false;
    std::string line = one_line(r.text);
    if (line.empty()) return false;
    if (last_stream_ms_ < 0 || r.start_ms < last_stream_ms_)  // the first, or listening restarted: by the clock
        offset_ = now_ms - start_ - r.end_ms;
    last_stream_ms_ = r.start_ms;
    Cue c{r.start_ms + offset_, r.end_ms + offset_, line, r.language, r.confidence};
    // Clips overlap, cues don't; and a clip already going when recording started counts from 0.
    c.start_ms = std::max<int64_t>(c.start_ms, cues_.empty() ? 0 : cues_.back().end_ms);
    c.end_ms = std::max(c.end_ms, c.start_ms);
    cues_.push_back(c);
    return true;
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
        std::string t = c.text;
        for (size_t at; (at = t.find("-->")) != std::string::npos;) t.replace(at, 3, "->");  // ends a cue's timing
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
    return ext.empty() ? ".txt" : ext;
}

}  // namespace rty::transcriber
