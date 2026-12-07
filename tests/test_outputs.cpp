// Unit test for the subtitle text rules and the output router.
#include <cstdio>
#include "outputs/on_screen.h"
#include "outputs/router.h"

using namespace rty;
using namespace rty::models;
static int g_fail = 0;

static void check(const char* name, bool ok) {
    std::printf("%s: %s\n", ok ? "pass" : "FAIL", name);
    if (!ok) g_fail = 1;
}

static Result res(uint32_t flags, const std::string& text) {
    Result r;
    r.flags = flags;
    r.text = text;
    return r;
}

struct FakeOutput : outputs::Output {
    bool can_start = true;
    int starts = 0, stops = 0;
    std::vector<std::string> got;
    bool start() override { return ++starts, can_start; }
    void on_result(const Result& r) override { got.push_back(r.text); }
    void stop() override { ++stops; }
};

int main() {
    outputs::SubtitleText t;
    t.apply(res(RESULT_PARTIAL, "hel"));
    check("partial shows", t.text() == "hel");
    t.apply(res(RESULT_PARTIAL, "hello wor"));
    check("partial replaces partial", t.text() == "hello wor");
    t.apply(res(RESULT_FINAL, "hello world."));
    check("final commits", t.text() == "hello world.");
    t.apply(res(RESULT_PARTIAL, "how"));
    check("partial follows committed", t.text() == "hello world. how");
    t.apply(res(RESULT_FINAL | RESULT_NEW_PARAGRAPH, "New topic."));
    check("new paragraph", t.text() == "hello world.\nNew topic.");
    t.apply(res(RESULT_NEW_PARAGRAPH | RESULT_FINAL, "Third."));
    check("keeps the last two paragraphs", t.text() == "New topic.\nThird.");
    check("no change reported", !t.apply(res(RESULT_PARTIAL, "")));
    t.apply(res(RESULT_CLEAR, ""));
    check("clear", t.text().empty());
    t.apply(res(0, "no flags"));
    check("no flags = final", t.text() == "no flags");
    for (int i = 0; i < 100; ++i) t.apply(res(RESULT_FINAL, "wörd"));
    check("trimmed to the limit", t.text().size() <= outputs::SubtitleText::MAX_BYTES);
    check("trimmed at a word", t.text().rfind("wörd", 0) == 0);

    logging::set_level(logging::Level::Off);
    outputs::Router router(logging::Logger("Test"));
    FakeOutput a, b;
    b.can_start = false;
    router.add("a", "1", &a);
    router.add("b", "1", &b);
    router.send(res(RESULT_FINAL, "nobody"));
    check("outputs start off", a.got.empty() && a.starts == 0);
    check("enable a", router.set_enabled("a", true) && router.find("a")->status == "running");
    check("enable twice starts once", router.set_enabled("a", true) && a.starts == 1);
    check("b can't start", !router.set_enabled("b", true) && !router.find("b")->running &&
                               router.find("b")->status == "couldn't start, see the log");
    check("unknown output", !router.set_enabled("c", true));
    router.send(res(RESULT_FINAL, "x"));
    check("only running outputs get results", a.got.size() == 1 && b.got.empty());
    router.stop_all();
    check("stop_all stops running ones only", a.stops == 1 && b.stops == 0 && router.find("a")->status == "off");
    return g_fail;
}
