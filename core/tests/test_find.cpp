// Unit test for Find a setting's matching (issue #79, SPEC section 1a).
#include "rty/app/find.h"
#include <windows.h>
#include "rty/core/utf8.h"
#include "rty_test.h"

using namespace rty::app::find;
using rty::narrow;

static std::vector<Item> items() {
    const std::vector<std::string> home = {"home"}, detection = {"home", "speech detection"}, subtitles = {"subtitles"};
    std::vector<Item> v;
    v.push_back({L"Home", L"", L"", L"", {}, false, 0, -1, home, "home"});
    v.push_back({L"Home",
                 L"What to listen to",
                 L"Sound",
                 L"Where the voices come from",
                 {L"Sound on this PC", L"Microphone (AT2020USB-XP)"},
                 false,
                 0,
                 1,
                 home,
                 "input.source"});
    v.push_back({L"Home",
                 L"What to listen to",
                 L"Show subtitles in",
                 L"",
                 {L"English", L"Japanese"},
                 false,
                 0,
                 2,
                 home,
                 "whisper-engine.translate"});
    v.push_back({L"Home › Speech detection", L"", L"", L"", {}, false, 1, -1, detection, "speech detection"});
    v.push_back(
        {L"Home › Speech detection", L"Detection", L"Voice filter", L"Keeps music out", {}, true, 1, 4, detection, ""});
    v.push_back({L"Subtitles", L"", L"", L"", {}, false, 2, -1, subtitles, "subtitles"});
    v.push_back({L"Subtitles",
                 L"",
                 L"Theme",
                 L"Colors of this window and of the subtitles",
                 {},
                 false,
                 2,
                 5,
                 subtitles,
                 "theme"});
    v.push_back({L"Subtitles", L"Text", L"Size", L"How big the letters are", {}, false, 2, 3, subtitles, "font_size"});
    v.push_back({L"Plugins › VRChat chatbox",
                 L"",
                 L"",
                 L"",
                 {},
                 false,
                 3,
                 -1,
                 {"plugins", "vrchat chatbox"},
                 "vrchat chatbox"});
    // Its toggle, under another name: the page stands for it by its ID.
    v.push_back(
        {L"Where subtitles go", L"", L"VRChat", L"", {}, false, 5, 0, {"where subtitles go"}, "vrchat chatbox"});
    v.push_back({L"About and help", L"", L"", L"", {}, false, 6, -1, {"about and help"}, "about and help"});
    v.push_back({L"Langue", L"Général", L"Réglage", L"", {}, false, 4, 0, {"language"}, ""});
    return v;
}

static void test_word_starts() {
    TEST_ASSERT_TRUE(word_starts(L"VRChat chatbox", L"vrc"));
    TEST_ASSERT_TRUE(word_starts(L"VRChat chatbox", L"CHAT"));      // the start of the second word
    TEST_ASSERT_FALSE(word_starts(L"VRChat chatbox", L"hat"));      // not a word's start
    TEST_ASSERT_TRUE(word_starts(L"Réglage", L"reg"));              // accents don't matter
    TEST_ASSERT_TRUE(word_starts(L"Microphone (AT2020)", L"at2"));  // after a bracket
}

static void test_search() {
    auto v = items();
    TEST_ASSERT_EQUAL(0, (int)search(v, L"m").size());  // one letter: nothing
    TEST_ASSERT_EQUAL(0, (int)search(v, L"qwzx").size());

    auto dark = search(v, L"dark");  // dark mode lives in Theme
    TEST_ASSERT_TRUE(dark.size() >= 1);
    TEST_ASSERT_EQUAL_STRING("Theme", narrow(dark[0].name).c_str());

    auto hits = search(v, L"mic");  // an everyday word first, then the choice it starts
    TEST_ASSERT_TRUE(hits.size() >= 2);
    TEST_ASSERT_EQUAL_STRING("Sound", narrow(hits[0].name).c_str());
    // The word goes before the place, or "Sound" would look unrelated to "mic" (#207).
    TEST_ASSERT_EQUAL_STRING("\"mic\" · Home › What to listen to", narrow(hits[0].place).c_str());
    TEST_ASSERT_EQUAL_STRING("Microphone (AT2020USB-XP)", narrow(hits[1].name).c_str());
    TEST_ASSERT_EQUAL_STRING("Home › Sound › a choice", narrow(hits[1].place).c_str());

    hits = search(v, L"voice");  // a name, then the description of another
    TEST_ASSERT_EQUAL_STRING("Voice filter", narrow(hits[0].name).c_str());
    TEST_ASSERT_EQUAL_STRING("Home › Speech detection › Detection · advanced", narrow(hits[0].place).c_str());
    TEST_ASSERT_EQUAL_STRING("Sound", narrow(hits[1].name).c_str());  // "Where the voices come from"

    hits = search(v, L"vrc");  // a page, under its parent
    TEST_ASSERT_EQUAL(1, (int)hits.size());
    TEST_ASSERT_EQUAL_STRING("VRChat chatbox", narrow(hits[0].name).c_str());
    TEST_ASSERT_EQUAL_STRING("Plugins", narrow(hits[0].place).c_str());

    hits = search(v, L"GPU");  // an everyday word for a page that isn't here: nothing
    TEST_ASSERT_EQUAL(0, (int)hits.size());
    hits = search(v, L"japan");
    TEST_ASSERT_EQUAL_STRING("Japanese", narrow(hits[0].name).c_str());
    hits = search(v, L"size");  // both the Subtitles page (everyday word) and the Size row
    TEST_ASSERT_EQUAL_STRING("Subtitles", narrow(hits[0].name).c_str());
    TEST_ASSERT_EQUAL_STRING("\"size\"", narrow(hits[0].place).c_str());  // a top page: only the word
    TEST_ASSERT_EQUAL_STRING("Size", narrow(hits[1].name).c_str());
    hits = search(v, L"huge size");  // every word must start a word
    TEST_ASSERT_EQUAL(0, (int)hits.size());
    hits = search(v, L"text big");
    TEST_ASSERT_EQUAL_STRING("Size", narrow(hits[0].name).c_str());
    TEST_ASSERT_EQUAL(search(v, L"color").size(), search(v, L"colour").size());  // British spelling
    TEST_ASSERT_EQUAL_STRING("Theme", narrow(search(v, L"colours")[0].name).c_str());
    TEST_ASSERT_EQUAL_STRING("About and help", narrow(search(v, L"update")[0].name).c_str());
    hits = search(v, L"font size");  // two words, any order, one an everyday word for the page
    TEST_ASSERT_EQUAL_STRING("Size", narrow(hits[0].name).c_str());
    TEST_ASSERT_EQUAL_STRING("Size", narrow(search(v, L"bigger")[0].name).c_str());
    hits = search(v, L"detect");  // a group's heading counts as a name; the advanced row after the page
    TEST_ASSERT_EQUAL_STRING("Speech detection", narrow(hits[0].name).c_str());
    TEST_ASSERT_EQUAL_STRING("Voice filter", narrow(hits[1].name).c_str());
    TEST_ASSERT_EQUAL(2, (int)search(v, L"home", 2).size());  // at most this many (of 6)
    hits = search(v, L"headphones");  // the UI audit's words: none is in the setting's own words
    TEST_ASSERT_EQUAL_STRING("Sound", narrow(hits[0].name).c_str());
    TEST_ASSERT_EQUAL_STRING("\"headphones\" · Home › What to listen to", narrow(hits[0].place).c_str());
    TEST_ASSERT_EQUAL_STRING("Theme", narrow(search(v, L"light mode")[0].name).c_str());
}

// Everyday words and double hits go by ID: in another language they find the same settings, under their names there.
static void test_other_language() {
    auto v = items();
    for (auto& it : v) {
        if (it.id == "input.source") it.label = L"Ses";
        if (it.id == "font_size") it.label = L"Boyut";
        if (it.path[0] == "subtitles") it.page = L"Altyazılar";
    }
    auto hits = search(v, L"mic");
    TEST_ASSERT_EQUAL_STRING("Ses", narrow(hits[0].name).c_str());
    TEST_ASSERT_EQUAL_STRING("Boyut", narrow(search(v, L"bigger")[0].name).c_str());
    TEST_ASSERT_EQUAL_STRING("Altyazılar", narrow(search(v, L"font")[0].name).c_str());
    TEST_ASSERT_EQUAL(1, (int)search(v, L"vrc").size());
}

// A place too wide is cut in the middle, so that the group it ends with stays (Ada).
static void test_shorten() {
    auto fits = [](size_t most) { return [most](const std::wstring& t) { return t.size() <= most; }; };
    const std::wstring place = L"\"gpu\" · Listening › Speech model › Speed and graphics card";
    TEST_ASSERT_EQUAL_STRING(narrow(place).c_str(), narrow(shorten(place, fits(100))).c_str());
    TEST_ASSERT_EQUAL_STRING("\"gpu\" · Listening › … › Speed and graphics card",
                             narrow(shorten(place, fits(50))).c_str());
    // Too narrow for any cut: the shortest one, the drawing cuts its end.
    TEST_ASSERT_EQUAL_STRING("\"gpu\" · Listening › … › Speed and graphics card",
                             narrow(shorten(place, fits(10))).c_str());
    TEST_ASSERT_EQUAL_STRING("Subtitles › Text", narrow(shorten(L"Subtitles › Text", fits(3))).c_str());  // no middle
}

RTY_TESTS(RUN_TEST(test_word_starts); RUN_TEST(test_search); RUN_TEST(test_other_language); RUN_TEST(test_shorten);)
