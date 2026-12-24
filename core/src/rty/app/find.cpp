#include "rty/app/find.h"
#include <windows.h>
#include <algorithm>
#include "rty/app/page_ids.h"

namespace rty::app::find {

namespace {

/// Everyday words and the setting they find (greta, SPEC section 1a).
struct Synonym {
    std::vector<std::wstring> words;  ///< what a user may type
    std::string target;               ///< the ID of the row or page it finds (find::Item::id)
};

/// The everyday words.
/// @return The table.
const std::vector<Synonym>& synonyms() {
    static const std::vector<Synonym> table = {
        {{L"mic", L"microphone"}, "input.source"},
        {{L"translate", L"translation"}, "whisper-engine.translate"},
        {{L"hotkey", L"keyboard"}, page_id::SHORTCUTS},
        {{L"gpu", L"vram"}, "whisper-engine.device"},  // greta: the setting that is about the GPU
        {{L"graphics card"}, page_id::SPEECH_MODEL},
        {{L"autostart", L"startup"}, "autostart"},
        {{L"record", L"transcript"}, "save to a file"},      // an ID: not shown
        {{L"chatbox", L"osc"}, "vrchat chatbox"},            // an ID: not shown
        {{L"font", L"color", L"size"}, page_id::SUBTITLES},  // "colour" is spelt "color" first (search())
        {{L"dark", L"light", L"dark mode", L"light mode", L"theme", L"colors"},  // not shown: words typed
         "theme"},                                              // greta: dark mode is looked for elsewhere
        {{L"update", L"updates", L"version"}, page_id::ABOUT},  // What's new is at its top
        {{L"bigger", L"smaller", L"larger"}, "font_size"},
        // The UI audit's suggestion 1: words people type that name none of the settings' own words.
        {{L"position", L"place"}, "place"},
        {{L"transparent", L"transparency", L"opacity", L"background"}, "see_through"},
        {{L"headphones", L"headset", L"speakers", L"audio"}, "input.source"},
        {{L"slow", L"lag", L"speed", L"faster", L"accuracy", L"quality"}, page_id::SPEECH_MODEL},
        {{L"call", L"calls", L"meeting", L"discord", L"zoom", L"teams"}, "setup"},
        {{L"pause"}, "shortcuts.listen"},
    };
    return table;
}

/// Whether one text is the other, case and accents aside.
/// @param a One.
/// @param b The other.
/// @return True if they're the same.
bool same(const std::wstring& a, const std::wstring& b) {
    return CompareStringEx(LOCALE_NAME_INVARIANT, NORM_IGNORECASE | NORM_IGNORENONSPACE, a.c_str(), (int)a.size(),
                           b.c_str(), (int)b.size(), nullptr, nullptr, 0) == CSTR_EQUAL;
}

/// Whether a text starts with what's typed, case and accents aside.
/// @param text The text, from where to look.
/// @param length Its length to the end.
/// @param typed What's typed.
/// @return True if it starts with it.
bool starts(const wchar_t* text, int length, const std::wstring& typed) {
    return FindNLSStringEx(LOCALE_NAME_INVARIANT, FIND_STARTSWITH | NORM_IGNORECASE | NORM_IGNORENONSPACE, text, length,
                           typed.c_str(), (int)typed.size(), nullptr, nullptr, nullptr, 0) >= 0;
}

/// What's typed, split into words.
/// @param typed What's typed.
/// @return Its words.
std::vector<std::wstring> words(const std::wstring& typed) {
    std::vector<std::wstring> out;
    std::wstring word;
    for (wchar_t c : typed + L" ") {
        if (!iswspace(c)) {
            word += c;
        } else if (!word.empty()) {
            out.push_back(word);
            word.clear();
        }
    }
    return out;
}

/// Whether every typed word starts a word of the text.
/// @param text The text.
/// @param typed The typed words.
/// @return True if each starts one.
bool all_start(const std::wstring& text, const std::vector<std::wstring>& typed) {
    return std::all_of(typed.begin(), typed.end(), [&](const std::wstring& w) { return word_starts(text, w); });
}

/// A page's own name: the part after the last " › " ("VRChat chatbox" of "Plugins › VRChat chatbox").
/// @param title The page's title.
/// @return Its name.
std::wstring last_part(const std::wstring& title) {
    size_t at = title.rfind(L" › ");
    return at == std::wstring::npos ? title : title.substr(at + 3);
}

/// The hit for an item, as the list shows it.
/// @param items The items.
/// @param i Which one.
/// @return Its hit.
Hit hit_for(const std::vector<Item>& items, size_t i) {
    const Item& it = items[i];
    Hit h{i, it.label, it.page};
    if (it.label.empty()) {  // a page: its name over where it is in the navigation
        h.name = last_part(it.page);
        h.place = h.name == it.page ? L"" : it.page.substr(0, it.page.size() - h.name.size() - 3);
    } else if (!it.group.empty()) {
        h.place += L" › " + it.group;
    }
    if (it.advanced) h.place += L" · advanced";
    return h;
}

/// Whether one typed word is an everyday word for an item: for "font" in "font size", the Subtitles page's rows.
/// @param word The typed word.
/// @param it The item.
/// @return True if it is a synonym naming the item's row or one of its pages.
bool means(const std::wstring& word, const Item& it) {
    for (auto& s : synonyms())
        for (auto& w : s.words) {
            if (!same(w, word)) continue;  // typed in full: "co" isn't "color"
            if (it.id == s.target || std::find(it.path.begin(), it.path.end(), s.target) != it.path.end()) return true;
        }
    return false;
}

}  // namespace

bool word_starts(const std::wstring& text, const std::wstring& typed) {
    if (typed.empty()) return true;
    for (size_t i = 0; i < text.size(); ++i) {
        bool start = i == 0 || !IsCharAlphaNumericW(text[i - 1]);
        if (start && IsCharAlphaNumericW(text[i]) && starts(text.c_str() + i, (int)(text.size() - i), typed))
            return true;
    }
    return false;
}

std::vector<Hit> search(const std::vector<Item>& items, const std::wstring& typed, size_t most) {
    std::vector<std::wstring> said = words(typed);
    for (auto& w : said)  // British spelling: the settings say "color"
        if (w.size() >= 5 && starts(w.c_str(), (int)w.size(), L"colou")) w.erase(4, 1);
    size_t letters = 0;
    for (auto& w : said) letters += w.size();
    if (letters < 2) return {};

    std::vector<Hit> tiers[4];  // everyday words, names, choices, the rest
    std::vector<bool> taken(items.size());
    // An everyday word: what's typed starts one ("micro" of "microphone"), and the setting it means is here.
    std::wstring whole;
    for (auto& w : said) whole += (whole.empty() ? L"" : L" ") + w;
    for (auto& s : synonyms())
        for (auto& w : s.words) {
            if (!starts(w.c_str(), (int)w.size(), whole)) continue;
            for (size_t i = 0; i < items.size(); ++i) {
                if (items[i].id != s.target || taken[i]) continue;
                taken[i] = true;
                Hit h = hit_for(items, i);
                // The word that found it, or the hit looks unrelated (#207); the name is right above it (Ada).
                h.place = L"\"" + whole + L"\"" + (h.place.empty() ? L"" : L" · ") + h.place;
                tiers[0].push_back(h);
            }
            break;
        }
    for (size_t i = 0; i < items.size(); ++i) {
        const Item& it = items[i];
        if (!taken[i] && all_start(it.label.empty() ? last_part(it.page) : it.label, said)) {
            tiers[1].push_back(hit_for(items, i));
            continue;
        }
        bool chose = false;
        for (auto& c : it.choices) {
            if (!all_start(c, said)) continue;
            Hit h = hit_for(items, i);
            h.name = c;
            h.place = it.page + L" › " + it.label + L" › a choice";
            tiers[2].push_back(h);
            chose = true;
            break;  // one choice a row: a list of devices would fill the hits
        }
        std::wstring all = it.page + L" " + it.group + L" " + it.label + L" " + it.description;
        if (!chose && !taken[i] && all_start(it.group, said)) {  // its group's heading counts as its name
            tiers[1].push_back(hit_for(items, i));
            continue;
        }
        // Every word starts a word of it, or is an everyday word for it ("font size"), in any order; an everyday word
        // counts only with another word in its name ("text size" isn't every Text setting).
        bool named = std::any_of(said.begin(), said.end(), [&](auto& w) { return word_starts(it.label, w); });
        if (!chose && !taken[i] &&
            std::any_of(said.begin(), said.end(), [&](auto& w) { return word_starts(all, w); }) &&
            std::all_of(said.begin(), said.end(),
                        [&](auto& w) { return word_starts(all, w) || (named && means(w, it)); }))
            tiers[3].push_back(hit_for(items, i));
    }
    // One hit a setting: a page that matches stands for rows that stand for it (its toggle on Where subtitles go, its
    // row on Plugins), and the same name in the same place comes once.
    std::vector<std::string> pages;
    for (auto& t : tiers)
        for (auto& h : t)
            if (items[h.item].label.empty()) pages.push_back(items[h.item].id);
    std::vector<Hit> ranked;  // by kind; in each, the advanced settings after the others ("language": Languages)
    for (auto& t : tiers) {
        std::stable_sort(t.begin(), t.end(),
                         [&](const Hit& a, const Hit& b) { return !items[a.item].advanced && items[b.item].advanced; });
        ranked.insert(ranked.end(), t.begin(), t.end());
    }
    std::vector<Hit> out;
    for (auto& h : ranked) {
        bool page = items[h.item].label.empty(), dup = false;
        for (auto& p : pages) dup |= !page && p == items[h.item].id;
        for (auto& o : out) dup |= same(o.name, h.name) && same(o.place, h.place);
        if (!dup && out.size() < most) out.push_back(h);
    }
    return out;
}

std::wstring shorten(const std::wstring& place, const std::function<bool(const std::wstring&)>& fits) {
    const std::wstring sep = L" › ";
    std::vector<std::wstring> parts;
    for (size_t at = 0;;) {
        size_t next = place.find(sep, at);
        parts.push_back(place.substr(at, next == std::wstring::npos ? std::wstring::npos : next - at));
        if (next == std::wstring::npos) break;
        at = next + sep.size();
    }
    if (parts.size() < 3 || fits(place)) return place;
    std::wstring cut;
    for (size_t from = 2; from < parts.size(); ++from) {  // parts[1] up to parts[from - 1] become "…"
        cut = parts[0] + sep + L"…";
        for (size_t i = from; i < parts.size(); ++i) cut += sep + parts[i];
        if (fits(cut)) break;
    }
    return cut;  // the end may still be cut by the drawing
}

}  // namespace rty::app::find
