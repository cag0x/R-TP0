#!/usr/bin/env python3
"""Checks the texts the user sees (docs/pages/texts.md):

- No new text is written into the code: it gets an entry in core/lang/en.ini. The files that still have old ones are
  listed with their number in LEFT below; a number may only go down. A string that only looks like a
  text (a class name, an IPC command) gets the comment `// not shown` on its line. Code that changes the case of a
  text counts too: "indir" must become "İndir" in Turkish, so an entry is written as it is shown.
- Every ID used in the code has an entry in en.ini, and every entry is used. IDs are written whole, never put together.
- Another language's file has no entry that en.ini lacks, and the same {placeholders}. What it lacks is only reported:
  the app shows English there.

shortcut: plugins are not checked, as they can't have entries of their own yet; add them once they can (#132).

Usage: check_texts.py            checks; prints what is wrong
       check_texts.py --list     every text still in the code, to see what is counted
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LANG = ROOT / "core/lang"
# How many texts each file still has in the code instead of in core/lang/en.ini (--list shows them). The numbers may
# only go down: after a file's texts have moved, lower its number to what the note says, and delete a row at 0.
LEFT = {
    "core/src/rty/app/about_page.cpp": 26,
    "core/src/rty/app/color_picker.cpp": 4,
    "core/src/rty/app/controls.cpp": 18,
    "core/src/rty/app/crash.cpp": 4,
    "core/src/rty/app/debug_window.cpp": 4,
    "core/src/rty/app/find.cpp": 1,
    "core/src/rty/app/find_box.cpp": 6,
    "core/src/rty/app/first_run.cpp": 59,
    "core/src/rty/app/home_page.cpp": 19,
    "core/src/rty/app/ipc.cpp": 1,
    "core/src/rty/app/ipc_results.cpp": 3,
    "core/src/rty/app/ipc_results.h": 1,
    "core/src/rty/app/main.cpp": 125,
    "core/src/rty/app/model_page.cpp": 4,
    "core/src/rty/app/outputs_page.cpp": 4,
    "core/src/rty/app/pipeline.cpp": 3,
    "core/src/rty/app/pipeline.h": 1,
    "core/src/rty/app/plugin_page.cpp": 10,
    "core/src/rty/app/plugins_page.cpp": 28,
    "core/src/rty/app/report.cpp": 4,
    "core/src/rty/app/report_window.cpp": 14,
    "core/src/rty/app/settings_window.cpp": 23,
    "core/src/rty/app/setups.cpp": 6,
    "core/src/rty/app/shell.cpp": 10,
    "core/src/rty/app/subtitles_page.cpp": 42,
    "core/src/rty/app/warnings.cpp": 1,
    "core/src/rty/core/audio_capture.cpp": 6,
    "core/src/rty/core/audio_file.cpp": 4,
    "core/src/rty/core/audio_play.cpp": 2,
    "core/src/rty/core/download.cpp": 26,
    "core/src/rty/core/glue.cpp": 1,
    "core/src/rty/core/hotkey.cpp": 19,
    "core/src/rty/core/lang.cpp": 1,
    "core/src/rty/core/presets.cpp": 14,
    "core/src/rty/core/presets.h": 1,
    "core/src/rty/core/render.cpp": 10,
    "core/src/rty/core/render.h": 6,
    "core/src/rty/core/settings.cpp": 6,
    "core/src/rty/outputs/router.cpp": 1,
    "core/src/rty/outputs/router.h": 1,
    "core/src/rty/pipeline/listening.cpp": 38,
    "core/src/rty/plugins/fields.cpp": 16,
    "core/src/rty/plugins/loader.cpp": 12,
    "core/src/rty/plugins/loader.h": 1,
}

# Comments, raw strings, strings and characters, in one pass, so that none is found inside another.
TOKEN = re.compile(
    r"""(?P<comment>//[^\n]*|/\*.*?\*/)
    |(?:u8|[LuU])?R"(?P<mark>[^()\\\s]{0,16})\((?P<raw>.*?)\)(?P=mark)"
    |(?:u8|[LuU])?"(?P<string>(?:\\.|[^"\\\n])*)"
    |(?<![0-9A-Fa-f])'(?:\\.[^'\n]*|[^'\\\n])'""",
    re.DOTALL | re.VERBOSE,
)
ID = re.compile(r"[a-z][a-z0-9_]*(?:\.[a-z0-9_]+)+")
PLURAL = re.compile(r"\.(zero|one|two|few|many|other)$")
CASE = re.compile(r"\b(?:towupper|towlower|toupper|tolower|Char(?:Upper|Lower)\w*|LCMAP_(?:UPPER|LOWER)CASE)\b")
PLACEHOLDER = re.compile(r"\{(\w+)\}")


def strings(code):
    """The string literals of a C++ file, as (line, text, the statement before it), and the (line, name) of the calls
    that change a text's case. Neighbouring literals are joined, as the compiler does; what has a `// not shown`
    comment on one of its lines is left out."""
    out, hidden = [], set()
    blank = list(code)  # the code without comments and strings, to look at what stands before a literal
    for m in TOKEN.finditer(code):
        first = code.count("\n", 0, m.start()) + 1
        if m["comment"]:
            if "not shown" in m["comment"]:
                hidden.add(first)
        elif m["raw"] is not None or m["string"] is not None:
            text = m["raw"] if m["raw"] is not None else m["string"]
            last = first + m[0].count("\n")
            if out and not "".join(blank[out[-1][3] : m.start()]).strip():
                out[-1] = (out[-1][0], out[-1][1] + text, out[-1][2], m.end(), out[-1][4] | {first, last})
            else:
                before = re.split(r"[;{}]", "".join(blank[max(0, m.start() - 400) : m.start()]))[-1]
                out.append((first, text, before, m.end(), {first, last}))
        for i in range(m.start(), m.end()):
            if blank[i] != "\n":
                blank[i] = " "
    cases = [(n, m[0]) for n, line in enumerate("".join(blank).split("\n"), 1) for m in CASE.finditer(line)]
    return (
        [(line, text, before) for line, text, before, _, lines in out if not lines & hidden],
        [(line, name) for line, name in cases if line not in hidden],
    )


def is_text(text, before):
    """Whether a string looks like one the user sees: words, or one word with a capital letter. Log lines, IPC replies
    and names used by Windows or the code don't."""
    log = re.search(r"\bLOG_[A-Z]+\s*\((.*)", before, re.DOTALL)
    if log:
        rest = log[1]
        while (shorter := re.sub(r"\([^()]*\)", "", rest)) != rest:
            rest = shorter
        if ")" not in rest:  # a ")" without its "(" ends the log call
            return False
    if re.search(r"^\s*#|\bstatic_assert\b|\bextern\b", before) or re.match(r"(ok|err)\b", text):
        return False
    text = re.sub(r"\\u2019|’", "'", text)
    text = re.sub(r"\\u[0-9A-Fa-f]{4}|\\x[0-9A-Fa-f]{2}|\\.|%[-+.0-9l]*[a-zA-Z]", " ", text)
    words = re.search(r"[A-Za-z](?:['-]?[A-Za-z])+[,.:;!?']? +[A-Za-z(]", text)
    return bool(words or re.fullmatch(r"\W*(?:[A-Z][a-z]+(?:['-][A-Za-z]+)*|OK)\W*", text))


def entries(ini, name, problems):
    """A language file's entries, {ID: text}. Adds what is wrong with the file itself to problems."""
    out, section = {}, ""
    for n, line in enumerate(ini.splitlines(), 1):
        line = line.strip()
        if not line or line[0] in ";#":
            continue
        if m := re.fullmatch(r"\[(\w+)\]", line):
            section = m[1]
            continue
        key, equals, text = (part.strip() for part in line.partition("="))
        id = f"{section}.{key}"
        if not equals or not ID.fullmatch(id):
            problems.append(f"{name}:{n}: not `id = text` in a [section]: {line}")
            continue
        if id in out:
            problems.append(f"{name}:{n}: {id} is there twice")
        if not text:
            problems.append(f"{name}:{n}: {id} is empty")
        quoted = len(text) > 1 and text[0] == text[-1] == '"'
        if quoted and not re.search(r'^" | "$|\\[n"]', text):  # quotes keep blanks at the ends, \n and \"
            problems.append(f"{name}:{n}: {id} starts and ends with a quote: the app drops both")
        if not quoted and "\\n" in text:
            problems.append(f"{name}:{n}: {id} has \\n, a line break only in a text in quotes")
        if name == "tr.ini" and re.search(r"\}[\w'’]", text):
            problems.append(f"{name}:{n}: {id} has a suffix after a value: the right one depends on the value")
        if re.search(r"[{}]", PLACEHOLDER.sub("", text)):
            problems.append(f"{name}:{n}: {id} has a brace that isn't part of a {{name}}")
        out[id] = text
    for id in out:
        if PLURAL.search(id) and PLURAL.sub(".other", id) not in out:
            problems.append(f"{name}: {id} needs {PLURAL.sub('.other', id)} too")
    return out


def placeholders(texts):
    """The {placeholders} of each ID. Plural forms are one ID, and only `.other` counts: "1 minute" needs no {count}."""
    return {
        PLURAL.sub("", id): set(PLACEHOLDER.findall(text))
        for id, text in texts.items()
        if not PLURAL.search(id) or id.endswith(".other")
    }


def check(sources, files, left):
    """Checks everything. sources: {path: C++ code}; files: {language: its INI text}; left: {path: old texts allowed}.
    Returns (problems, notes, {path: [(line, text)]} of the texts in the code)."""
    problems, notes, found, used = [], [], {}, {}
    english = placeholders(entries(files["en"], "en.ini", problems))
    sections = {id.split(".")[0] for id in english}
    for path, code in sources.items():
        literals, cases = strings(code)
        for line, name in cases:
            found.setdefault(path, []).append((line, f"({name}: changes the case)"))
        for line, text, before in literals:
            in_call = re.search(r"\b(text|Text)\s*[({][^,]*$", before)
            if ID.fullmatch(text) and (in_call or text.split(".")[0] in sections):
                used.setdefault(text, f"{path}:{line}")
            elif is_text(text, before):
                found.setdefault(path, []).append((line, text))
    for id, where in used.items():
        if id not in english:
            problems.append(f"{where}: {id} has no entry in core/lang/en.ini")
    problems += [f"en.ini: {id} isn't used in the code" for id in english if id not in used]

    for path in sorted(found.keys() | left.keys()):
        now, allowed = len(found.get(path, [])), left.get(path, 0)
        if now > allowed:
            problems.append(f"{path}: {now} texts in the code, {allowed} allowed (--list shows them)")
        elif now < allowed:
            notes.append(f"{path}: {now} texts left, {allowed} in the list: lower it in check_texts.py's LEFT")

    for language, ini in files.items():
        if language == "en":
            continue
        theirs = placeholders(entries(ini, f"{language}.ini", problems))
        for id, names in theirs.items():
            if id not in english:
                problems.append(f"{language}.ini: {id} isn't in en.ini")
            elif names != english[id]:
                problems.append(f"{language}.ini: {id} has {sorted(names)}, en.ini has {sorted(english[id])}")
        if missing := [id for id in english if id not in theirs]:
            notes.append(f"{language}.ini: {len(missing)} texts missing, shown in English: {', '.join(missing)}")
    return problems, notes, found


def main(argv):
    paths = [p for p in sorted((ROOT / "core/src/rty").rglob("*.[ch]*")) if p.parent.name != "bench"]
    sources = {str(p.relative_to(ROOT)): p.read_text(encoding="utf-8") for p in paths}
    files = {p.stem: p.read_text(encoding="utf-8") for p in sorted(LANG.glob("*.ini"))}
    problems, notes, found = check(sources, files, LEFT)
    if "--list" in argv:
        for path, texts in found.items():
            for line, text in texts:
                print(f"{path}:{line}: {text}")
        return 0
    for note in notes:
        print("note:", note)
    for problem in problems:
        print(problem, file=sys.stderr)
    if problems:
        print("see docs/pages/texts.md", file=sys.stderr)
    return 1 if problems else 0


def self_test():
    def run(code, en="[a]\nb = B {x}\n", left=None, **others):
        problems, notes, _ = check({"f.cpp": code}, {"en": en, **others}, left or {})
        return problems, notes

    use = 'text("a.b");'
    assert run(use) == ([], [])
    assert run(use + 'show(L"Hello there");')[0]
    assert run(use + 'show(L"Hello there");', left={"f.cpp": 1}) == ([], [])
    assert run(use, left={"f.cpp": 1})[1]  # fewer than listed: only a note
    assert run(use + '\nshow(L"Hello there");  // not shown') == ([], [])
    assert run(use + '// "Hello there"\nLOG_INFO(log, "It is %s", x); return "err no such thing";') == ([], [])
    assert run(use + 'LOG_WARN(log, "It is %s", x()), show("Hello there");')[0]
    for shown in ("What's new", "Don\\u2019t ask", "Couldn't start", "See-through", "Wi-Fi", "On", "OK", "Start"):
        assert run(use + f'show("{shown}");')[0], shown
    for name in ("on-screen", "linger_ms", "SHA256", "%s: %d", "run.log"):
        assert run(use + f'show("{name}");') == ([], []), name
    assert run(use + "char c = '\"'; int n = 1'000; show(\"Hello there\");")[0]  # neither starts a string
    assert run(use + "s[0] = towupper(s[0]);")[0]
    assert run(use + 'text("a.c");')[0] and run("")[0]  # no entry; an entry nobody uses
    assert run(use, de="[a]\nb = {x} B\n") == ([], [])
    assert run(use, de="[a]\n")[1] and not run(use, de="[a]\n")[0]
    assert run(use, de="[a]\nb = B\n")[0] and run(use, de="[a]\nb = {x}\nc = C\n")[0]
    assert run(use, tr="[a]\nb = {x}'i\n")[0] and not run(use, de="[a]\nb = {x}s\n")[0]
    plural = "[a]\nb.one = 1 day\nb.other = {count} days\n"
    assert run(use, plural) == ([], [])
    assert run(use, "[a]\nb.one = 1 day\n")[0]
    for bad in ('"B"', "B\\nC", "{x", ""):
        assert run(use, f"[a]\nb = {bad}\n")[0], bad
    assert run(use, '[a]\nb = "B\\nC"\n') == ([], [])


if __name__ == "__main__":
    self_test()
    sys.exit(main(sys.argv[1:]))
