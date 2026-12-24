// Unit test for the transcriber's rules (transcript.h): cue timing and the file formats.
#include "../transcript.h"
#include "miniz.h"
#include "rty_test.h"

using namespace rty;
using rty::transcriber::Cue;
using rty::transcriber::Transcript;

static models::Result final_at(const std::string& text, int64_t start_ms, int64_t end_ms) {
    models::Result r;
    r.flags = models::RESULT_FINAL;
    r.text = text;
    r.start_ms = start_ms;
    r.end_ms = end_ms;
    return r;
}

static void test_first_cue_ends_when_it_arrives() {
    Transcript t;
    t.start(10000);
    TEST_ASSERT_TRUE(t.on_result(final_at("Hello.", 50000, 52000), 15000));  // 5 s into the recording, 2 s long
    TEST_ASSERT_EQUAL(3000, t.cues()[0].start_ms);
    TEST_ASSERT_EQUAL(5000, t.cues()[0].end_ms);
}
static void test_saving_that_starts_mid_sentence() {
    Transcript t;
    t.start(100000);
    t.on_result(final_at("One.", 50000, 56000), 101000);  // 6 s long, 5 of them before the start
    t.on_result(final_at("Two.", 57000, 59000), 104000);  // spoken 2 to 4 s into the recording
    TEST_ASSERT_EQUAL(0, t.cues()[0].start_ms);
    TEST_ASSERT_EQUAL(1000, t.cues()[0].end_ms);
    TEST_ASSERT_EQUAL(2000, t.cues()[1].start_ms);
    TEST_ASSERT_EQUAL(4000, t.cues()[1].end_ms);
    t.start(200000);
    t.on_result(final_at("A long one.", 0, 26000), 202000);  // the longest clip, nearly all of it before the start
    t.on_result(final_at("Next.", 27000, 29000), 205000);
    TEST_ASSERT_EQUAL(0, t.cues()[0].start_ms);
    TEST_ASSERT_EQUAL(2000, t.cues()[0].end_ms);
    TEST_ASSERT_EQUAL(3000, t.cues()[1].start_ms);
    TEST_ASSERT_EQUAL(5000, t.cues()[1].end_ms);
}
static void test_later_cues_keep_the_streams_spacing() {
    Transcript t;
    t.start(0);
    t.on_result(final_at("One.", 1000, 2000), 3000);   // placed at 2000..3000
    t.on_result(final_at("Two.", 4000, 5000), 99999);  // the clock doesn't matter now: 5000..6000
    TEST_ASSERT_EQUAL(5000, t.cues()[1].start_ms);
    TEST_ASSERT_EQUAL(6000, t.cues()[1].end_ms);
}
static void test_overlapping_clips_dont_overlap_cues() {
    Transcript t;
    t.start(0);
    t.on_result(final_at("One.", 0, 2000), 2000);
    t.on_result(final_at("Two.", 1500, 3000), 3000);  // starts with 500 ms of the previous clip
    TEST_ASSERT_EQUAL(2000, t.cues()[1].start_ms);
}
static void test_restarted_stream_is_placed_by_the_clock() {
    Transcript t;
    t.start(0);
    t.on_result(final_at("One.", 60000, 61000), 1000);
    t.on_result(final_at("Two.", 500, 1500), 20000);  // listening restarted: the stream counts from 0 again
    TEST_ASSERT_EQUAL(19000, t.cues()[1].start_ms);
}
// Listening restarted, and its first clip starts later in the new stream than the last one did in the old (#226).
static void test_restarted_stream_with_a_later_start() {
    Transcript t;
    t.start(0);
    t.on_result(final_at("One.", 1000, 9000), 10000);
    t.on_result(final_at("Two.", 2000, 5000), 100000);  // ends before One did: a new stream
    TEST_ASSERT_EQUAL(97000, t.cues()[1].start_ms);
    TEST_ASSERT_EQUAL(100000, t.cues()[1].end_ms);
}
// The app says the stream started over (RESULT_RESTART): the next clip is placed by the clock, though its times go on
// as if it were the same stream (#226).
static void test_restart_flag_places_by_the_clock() {
    Transcript t;
    t.start(0);
    t.on_result(final_at("One.", 1000, 2000), 3000);
    models::Result restart;
    restart.flags = models::RESULT_CLEAR | models::RESULT_RESTART;
    TEST_ASSERT_FALSE(t.on_result(restart, 4000));  // no cue of its own
    t.on_result(final_at("Two.", 5000, 6000), 50000);
    TEST_ASSERT_EQUAL(2, (int)t.cues().size());
    TEST_ASSERT_EQUAL(49000, t.cues()[1].start_ms);
    TEST_ASSERT_EQUAL(50000, t.cues()[1].end_ms);
}
// Clips that overlap are still one stream.
static void test_one_stream_stays_one() {
    Transcript t;
    t.start(0);
    t.on_result(final_at("One.", 0, 5000), 6000);
    t.on_result(final_at("Two.", 4500, 10000), 11000);
    TEST_ASSERT_EQUAL(11000, t.cues()[1].end_ms);
}
static void test_only_final_text_counts() {
    Transcript t;
    t.start(0);
    models::Result partial = final_at("maybe", 0, 100);
    partial.flags = models::RESULT_PARTIAL;
    TEST_ASSERT_FALSE(t.on_result(partial, 100));
    TEST_ASSERT_FALSE(t.on_result(final_at("  ", 0, 100), 100));
    TEST_ASSERT_TRUE(t.on_result(final_at(" two\nlines ", 0, 100), 100));
    ASSERT_STR("two lines", t.cues()[0].text);
    t.start(200);  // a new recording starts empty
    TEST_ASSERT_EQUAL(0, t.cues().size());
}
// The lines a text of 26 s, the longest clip, is split into, joined with "|". Their times are checked on the way: none
// is empty or overlaps, and together they fill the clip.
static std::string split(const std::string& text) {
    std::vector<Cue> whole = {{1000, 27000, text, "xx", 0.5f}};
    std::string out;
    int64_t at = 1000;
    for (auto& line : transcriber::split_sentences(whole)) {
        TEST_ASSERT_EQUAL(at, line.start_ms);
        TEST_ASSERT_GREATER_THAN(line.start_ms, line.end_ms);
        ASSERT_STR("xx", line.language);
        at = line.end_ms;
        out += (out.empty() ? "" : "|") + line.text;
    }
    TEST_ASSERT_EQUAL(27000, at);
    return out;
}
static void test_sentence_ends() {
    ASSERT_STR("One sentence.", split("One sentence."));
    ASSERT_STR("no punctuation", split("no punctuation"));
    ASSERT_STR("Really?|Yes!|Then we go.", split("Really? Yes! Then we go."));
    // abbreviations, initials, numbers, dots, a quote that goes on
    ASSERT_STR("Dr. Smith paid 3.5 million.|Mr. Brown left.", split("Dr. Smith paid 3.5 million. Mr. Brown left."));
    ASSERT_STR("J. R. Tolkien lived in the U.S. until 1990.|Then he left.",
               split("J. R. Tolkien lived in the U.S. until 1990. Then he left."));
    ASSERT_STR("Am 3. Mai kam Hr. Meier, z.B. mit Dr. Kurz.|Gut.",
               split("Am 3. Mai kam Hr. Meier, z.B. mit Dr. Kurz. Gut."));
    ASSERT_STR("Wait... what?|Well...|I see.", split("Wait... what? Well... I see."));
    ASSERT_STR("\"Go!\" he said.|We went.", split("\"Go!\" he said. We went."));
}
static void test_other_scripts() {
    ASSERT_STR("你好。|你在哪里？|我在家！", split("你好。你在哪里？我在家！"));                        // Chinese
    ASSERT_STR("はい。|「そうです。」|値段は3.5です。", split("はい。「そうです。」値段は3.5です。"));  // Japanese
    ASSERT_STR("नमस्ते।|आप कैसे हैं?|ठीक।", split("नमस्ते। आप कैसे हैं? ठीक।"));                                    // Hindi
    ASSERT_STR("مرحبا.|كيف حالك؟|بخير.", split("مرحبا. كيف حالك؟ بخير."));                              // Arabic
    // a clip cut off after an opening bracket: nothing gets lost
    ASSERT_STR("One.|Two.|He moved to the U.S. 「", split("One. Two. He moved to the U.S. 「"));
    ASSERT_STR("はい。|そうです。「", split("はい。そうです。「"));
}
static void test_long_sentences_are_cut_between_words() {
    ASSERT_STR(
        "so i went to the store and then i saw this guy who was carrying a|huge box and he asked me whether i could "
        "help him with it,|and of course i said yes because he looked really tired and it was hot",
        split("so i went to the store and then i saw this guy who was carrying a huge box and he asked me whether i "
              "could help him with it, and of course i said yes because he looked really tired and it was hot"));
    // no spaces: after a comma, else where the language breaks a line
    ASSERT_STR(
        "私は昨日友達と一緒に新しい映画を見ました、|そのあと家に帰って晩ご飯を作りながら音楽を聞いていました。",
        split("私は昨日友達と一緒に新しい映画を見ました、そのあと家に帰って晩ご飯を作りながら音楽を聞いていました。"));
    std::string word(200, 'a');
    ASSERT_STR(word, split(word));  // one word stays whole
}
static void test_lines_too_short_to_read_stay_together() {
    std::vector<Cue> cues = {{0, 1500, "Yes. No. Of course."}, {2000, 2000, "One. Two."}};  // 1.5 s, and no time at all
    auto lines = transcriber::split_sentences(cues);
    TEST_ASSERT_EQUAL(2, lines.size());
    ASSERT_STR("Yes. No. Of course.", lines[0].text);
    ASSERT_STR("One. Two.", lines[1].text);
    TEST_ASSERT_EQUAL(0, transcriber::split_sentences({}).size());
}
static void test_formats() {
    std::vector<Cue> cues = {{0, 1500, "Hello."}, {3723004, 3724000, "a --> b"}};
    ASSERT_STR("01:02:03,004", transcriber::timestamp(3723004, ','));
    ASSERT_STR("1\n00:00:00,000 --> 00:00:01,500\nHello.\n\n2\n01:02:03,004 --> 01:02:04,000\na --> b\n\n",
               transcriber::srt(cues));
    ASSERT_STR("WEBVTT\n\n00:00:00.000 --> 00:00:01.500\nHello.\n\n01:02:03.004 --> 01:02:04.000\na --&gt; b\n\n",
               transcriber::vtt(cues));
    // < starts a tag and & a reference in WebVTT: players would hide or change the words (#227)
    ASSERT_STR("WEBVTT\n\n00:00:00.000 --> 00:00:01.000\nI &lt;3 you &amp; me &gt; \"them\"\n\n",
               transcriber::vtt({Cue{0, 1000, "I <3 you & me > \"them\""}}));
    ASSERT_STR("Hello.\na --> b\n", transcriber::text(cues));
}

static void test_jsonl() {
    std::vector<Cue> cues = {{0, 1500, "Say \"hi\".", "ja", 0.5f}, {2000, 2500, "No more."}};
    ASSERT_STR(
        "{\"confidence\":0.5,\"end_ms\":1500,\"language\":\"ja\",\"start_ms\":0,\"text\":\"Say \\\"hi\\\".\"}\n"
        "{\"end_ms\":2500,\"start_ms\":2000,\"text\":\"No more.\"}\n",
        transcriber::jsonl(cues));
}
static void test_ass() {
    std::string ass = transcriber::ass({{3723004, 3724000, "a {b}"}});
    TEST_ASSERT_TRUE(ass.rfind("[Script Info]\n", 0) == 0);
    TEST_ASSERT_TRUE(ass.find("\nDialogue: 0,1:02:03.00,1:02:04.00,Default,,0,0,0,,a (b)\n") != std::string::npos);
}
static void test_rst() {
    ASSERT_STR("T\n=\n\n``00:00:01`` a\\*b\\_c\n\n", transcriber::rst({{1500, 2000, "a*b_c"}}, "T"));
    ASSERT_STR("\u65e5\n===\n\n", transcriber::rst({}, "\u65e5"));  // a wide character: underline at least 2
}

static void test_docx() {
    std::string zip = transcriber::docx({{1500, 2000, "a < b & c"}}, "T");
    mz_zip_archive a{};
    TEST_ASSERT_TRUE(mz_zip_reader_init_mem(&a, zip.data(), zip.size(), 0));
    TEST_ASSERT_EQUAL(3, mz_zip_reader_get_num_files(&a));
    TEST_ASSERT_TRUE(mz_zip_reader_locate_file(&a, "[Content_Types].xml", nullptr, 0) >= 0);
    TEST_ASSERT_TRUE(mz_zip_reader_locate_file(&a, "_rels/.rels", nullptr, 0) >= 0);
    size_t size = 0;
    char* doc = (char*)mz_zip_reader_extract_file_to_heap(&a, "word/document.xml", &size, 0);
    TEST_ASSERT_NOT_NULL(doc);
    std::string xml(doc, size);
    mz_free(doc);
    mz_zip_reader_end(&a);
    TEST_ASSERT_TRUE(xml.find(">00:00:01 </w:t>") != std::string::npos);
    TEST_ASSERT_TRUE(xml.find(">a &lt; b &amp; c</w:t>") != std::string::npos);
}

static void test_text_template() {
    std::string error;
    ASSERT_STR("# T\n- 00:00:01,500 Hi. (ja)\n",
               transcriber::render_template({{1500, 2000, "Hi.", "ja"}}, "T",
                                            "# {{ title }}\n{% for c in cues %}- {{ c.start }} {{ c.text }} "
                                            "({{ c.language }})\n{% endfor %}",
                                            error));
    ASSERT_STR("", error);
    ASSERT_STR("", transcriber::render_template({}, "T", "{% for %}", error));
    TEST_ASSERT_TRUE(error.size() > 0);
    ASSERT_STR(".md", transcriber::template_extension("C:\\t\\notes.md.inja"));
    ASSERT_STR(".html", transcriber::template_extension("page.html"));
    ASSERT_STR(".template.txt", transcriber::template_extension("plain.j2"));  // never over the .txt (#238)
    ASSERT_STR(".template.txt", transcriber::template_extension("notes.txt"));
    ASSERT_STR(".template.srt", transcriber::template_extension("subs.srt.jinja"));
}

// Recording stopped in mid-talk (issue #16): the clip's text comes later, and only what was said before counts.
static void test_cut_at_the_stop() {
    Transcript t;
    t.start(1000);
    TEST_ASSERT_TRUE(t.on_result(final_at("Before.", 0, 2000), 3000));
    TEST_ASSERT_TRUE(t.on_result(
        final_at("I said this one in time. This one was going on. And this came after it.", 2000, 14000), 0));
    TEST_ASSERT_EQUAL(14000, t.cues()[1].end_ms);
    Transcript all = t, none = t;
    ASSERT_STR("And this came after it.", t.cut(1000 + 8000));
    TEST_ASSERT_EQUAL(2, t.cues().size());
    ASSERT_STR("I said this one in time. This one was going on.", t.cues()[1].text);
    TEST_ASSERT_INT_WITHIN(1500, 10000, t.cues()[1].end_ms);
    ASSERT_STR("", all.cut(1000 + 14000));
    TEST_ASSERT_EQUAL(14000, all.cues()[1].end_ms);
    ASSERT_STR("I said this one in time. This one was going on. And this came after it.", none.cut(1000 + 2000));
    TEST_ASSERT_EQUAL(1, none.cues().size());  // the lines that were there stay
    ASSERT_STR("", none.cut(1000 + 2000));
    ASSERT_STR("", Transcript().cut(0));
    Transcript japanese;  // no spaces between sentences
    japanese.start(0);
    TEST_ASSERT_TRUE(japanese.on_result(final_at("これは最初の文です。これは次の文です。", 0, 10000), 10000));
    ASSERT_STR("これは次の文です。", japanese.cut(4000));
    for (int64_t at : {3000, 9000}) {  // bytes that aren't UTF-8 (whisper.cpp may cut a letter in two): the same cuts
        Transcript broken, good;
        broken.start(0), good.start(0);
        TEST_ASSERT_TRUE(
            broken.on_result(final_at("First \xff one \xff. Second one here. Third one here.", 0, 10000), 0));
        TEST_ASSERT_TRUE(good.on_result(
            final_at("First \xe3\x81\x82 one \xe3\x81\x82. Second one here. Third one here.", 0, 10000), 0));
        ASSERT_STR(good.cut(at).c_str(), broken.cut(at));
        TEST_ASSERT_EQUAL(good.cues().size(), broken.cues().size());
        TEST_ASSERT_EQUAL(good.cues()[0].text.size(), broken.cues()[0].text.size());  // U+FFFD and あ: 3 bytes each
    }
    ASSERT_STR("これは最初の文です。", japanese.cues()[0].text);
}

RTY_TESTS(RUN_TEST(test_first_cue_ends_when_it_arrives); RUN_TEST(test_saving_that_starts_mid_sentence);
          RUN_TEST(test_later_cues_keep_the_streams_spacing); RUN_TEST(test_overlapping_clips_dont_overlap_cues);
          RUN_TEST(test_restarted_stream_is_placed_by_the_clock); RUN_TEST(test_restarted_stream_with_a_later_start);
          RUN_TEST(test_restart_flag_places_by_the_clock); RUN_TEST(test_one_stream_stays_one);
          RUN_TEST(test_only_final_text_counts); RUN_TEST(test_cut_at_the_stop); RUN_TEST(test_sentence_ends);
          RUN_TEST(test_other_scripts); RUN_TEST(test_long_sentences_are_cut_between_words);
          RUN_TEST(test_lines_too_short_to_read_stay_together); RUN_TEST(test_formats); RUN_TEST(test_jsonl);
          RUN_TEST(test_ass); RUN_TEST(test_rst); RUN_TEST(test_docx); RUN_TEST(test_text_template);)
