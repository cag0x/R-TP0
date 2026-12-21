# Texts {#texts}

Every text the user sees gets an entry in `core/lang/en.ini` and is shown by its ID, so that it can be translated
(issue #132). So far the tray icon's texts are there; the others still stand in the code and move over file by file.

## Adding a text

1. Add it to `core/lang/en.ini`, in the section of its place, written exactly as it is shown:

   ```ini
   [tray]
   ; {version} is a number like 1.2.0
   update = Update to {version}…
   ```

2. Show it: `rty::lang::text("tray.update", {{"version", version}})`.

The prefix of an ID says where the text stands (`tip_` a tooltip, `note_` a notification), the rest what it says, not
how it looks. A comment above the entry tells translators where the text stands and what its values are; a value is
explained once per section, where it first appears. The file is UTF-8, one entry
a line. A text that starts and ends with a quote would lose both quotes, and `\n` is a line break only inside them.

- **Whole sentences.** Don't join parts in the code or cut a finished text: other languages put the words in another
  order. Two cases are two entries.
- **Values** go by name, `{folder}`, so a translation can move them. A `std::wstring` is shown as it is. A number is
  written as the language writes it (`{"size", 1234.5, 1}` is 1,234.5 in English and 1.234,5 in German), so pass a
  version or a port as text. A value can be another rty::lang::Text.
- **Plurals.** A number named `count` picks the entry: `failed.one`, `failed.other`, in other languages also `few` and
  `many`. The ID in the code is `failed`.
- **What stays on screen** keeps the rty::lang::Text (ID and values) and not the finished words, to show them again when
  the language changes.

The log, IPC replies and the text of a problem report stay in English and are not entries. Plugins can't use this
yet: each DLL would have texts of its own, always in English.

An ID that has no entry shows itself ("tray.nope"). A text missing in a language is shown in English.

## The check

`tools/check_texts.py` runs on every commit and in CI. It fails on

- a new text in the code under `core/src/rty` (not the benchmark's), and code that changes the case of a text. If it
  isn't shown to the user, such as an IPC command or a font's name, put `// not shown` on its line. `tools/hard_coded_texts.txt` has the
  number of old ones per file; after moving some, lower it with `tools/check_texts.py --update`.
- an ID without an entry, or an entry that the code doesn't use. Write IDs whole, don't put them together.
- another language's entry that `en.ini` doesn't have or that has other values, and in Turkish a suffix right after a
  value. Texts that a language lacks are only listed.

Plugins aren't checked yet.

## Trying it

- `--lang long` makes every entry 40 % longer: what is cut off or overlaps won't fit in German either.
- `--lang <language>`, such as `de`, uses that language for this run, also its numbers and plurals. Its texts come from
  `core/lang/<language>.ini`, if it is there when the app is built, and from `languages\<language>.ini` in the settings
  folder, which wins. What's wrong with that file is in the log.
- `ctest --test-dir build -R '^lang\.'` tests values, plurals, numbers and broken files.
