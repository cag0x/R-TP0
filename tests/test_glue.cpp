// Unit test for gluing the texts of overlapping clips.
#include "core/glue.h"
#include <cstdio>
#include <string>

using rty::text::drop_overlap;
static int g_fail = 0;
static void check(const char* name, const std::string& got, const std::string& want) {
    bool ok = got == want;
    std::printf("%s: %s%s\n", ok ? "pass" : "FAIL", name, ok ? "" : (" -> \"" + got + "\"").c_str());
    if (!ok) g_fail = 1;
}

int main() {
    check("drops the repeated words", drop_overlap("So my fellow Americans.", "Americans, ask not what"),
          "ask not what");
    check("longest run wins", drop_overlap("what you can do for", "can do for your country"), "your country");
    check("case and punctuation ignored", drop_overlap("ask NOT!", "not, what your"), "what your");
    check("no overlap: unchanged", drop_overlap("hello there", "general kenobi"), "general kenobi");
    check("all repeated: empty", drop_overlap("one two three", "two three"), "");
    check("empty previous", drop_overlap("", "hello"), "hello");
    check("only up to max_words", drop_overlap("a b c d", "a b c d e", 3), "a b c d e");
    check("UTF-8 words compare as they are", drop_overlap("naïve café", "café au lait"), "au lait");
    check("punctuation-only tokens skipped", drop_overlap("it's done -", "- done right"), "right");
    return g_fail;
}
