// Unit test for rty::render::wrap. Each character is 10 px wide.
#include "../src/render.h"
#include <cstdio>

using Paragraphs = std::vector<std::vector<std::wstring>>;
static int g_fail = 0;

static void check(const char* name, const Paragraphs& got, const Paragraphs& want) {
    if (got == want) {
        std::printf("pass: %s\n", name);
        return;
    }
    std::printf("FAIL: %s\n  got:", name);
    for (auto& p : got) {
        std::printf(" |");
        for (auto& l : p) std::printf(" '%ls'", l.c_str());
    }
    std::printf("\n");
    g_fail = 1;
}

int main() {
    auto measure = [](const std::wstring& s) { return (int)s.size() * 10; };
    using rty::render::wrap;
    check("fits on one line", wrap(L"hello world", 200, measure), {{L"hello world"}});
    check("wraps at the width", wrap(L"aaa bbb ccc", 70, measure), {{L"aaa bbb", L"ccc"}});
    check("exact fit stays", wrap(L"aaa bbb", 70, measure), {{L"aaa bbb"}});
    check("long word gets its own line", wrap(L"a verylongword b", 50, measure), {{L"a", L"verylongword", L"b"}});
    check("newline splits paragraphs", wrap(L"one\ntwo", 200, measure), {{L"one"}, {L"two"}});
    check("spaces collapse", wrap(L"  a   b  ", 200, measure), {{L"a b"}});
    check("empty text is one empty line", wrap(L"", 200, measure), {{L""}});
    check("empty paragraph kept", wrap(L"a\n\nb", 200, measure), {{L"a"}, {L""}, {L"b"}});
    return g_fail;
}
