// Unit test for the INI settings files.
#include "core/settings.h"
#include <windows.h>
#include <cstdio>
#include <string>

using rty::settings::Ini;
static int g_fail = 0;
static void check(const char* name, bool ok) {
    std::printf("%s: %s\n", ok ? "pass" : "FAIL", name);
    if (!ok) g_fail = 1;
}
static std::string get(const Ini& ini, const char* s, const char* k) {
    std::string v;
    return ini.get(s, k, v) ? v : "<missing>";
}

int main() {
    Ini ini;
    std::string why;
    check("parses", ini.parse("; comment\n[style]\nfont_size = 28\ntext_color=#FFFFFFFF\n\n[input]\nsource=Mic: A; B\n", why));
    check("value", get(ini, "style", "font_size") == "28");
    check("# inside a value kept", get(ini, "style", "text_color") == "#FFFFFFFF");
    check("; inside a value kept", get(ini, "input", "source") == "Mic: A; B");
    check("missing key", get(ini, "style", "nope") == "<missing>");
    check("bad line refused", !ini.parse("[a]\nno equals sign\n", why) && why == "can't read line 2");

    Ini out;
    out.set("page", "prefix", " > ");
    out.set("page", "quote", "\"hi\" \\ there");
    out.set("page", "lines", "one\ntwo");
    out.set("page", "plain", "Speakers (Realtek(R) Audio)");
    out.set("page", "empty", "");
    out.set("other", "x", "1");
    out.set("page", "plain", "changed");
    std::string text = out.text();
    check("written in order", text.rfind("[page]\nprefix=", 0) == 0 && text.find("\n\n[other]\nx=1\n") != std::string::npos);
    Ini back;
    check("reads back", back.parse(text, why));
    for (const char* k : {"prefix", "quote", "lines", "plain", "empty"})
        check(("round trip: " + std::string(k)).c_str(), get(back, "page", k) == get(out, "page", k));
    check("overwritten in place", get(back, "page", "plain") == "changed");

    // Files: saved through a temp file, folders made, a missing file is empty.
    wchar_t tmp[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    std::wstring dir = std::wstring(tmp) + L"rty-test-settings-ç", path = dir + L"\\sub\\settings.ini";
    DeleteFileW(path.c_str());
    Ini file;
    check("missing file loads empty", file.load(path, why) && file.text().empty());
    check("saves into new folders (non-ASCII path)", out.save(path, why));
    check("loads what was saved", file.load(path, why) && file.text() == text);
    DeleteFileW(path.c_str());
    RemoveDirectoryW((dir + L"\\sub").c_str());
    RemoveDirectoryW(dir.c_str());
    return g_fail;
}
