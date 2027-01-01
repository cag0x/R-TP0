# IPC: driving the app {#ipc}

The app takes commands over TCP on `127.0.0.1:47800`, one line each, with one reply line back (a line break inside a
reply, such as a subtitle's two paragraphs in `state`, is sent as `\n`). Tests drive it this way, and so can you:
every feature has a command, so it can be checked without a person at the screen.

## Sending a command

```sh
build/r-tp0.exe --send ping            # ok pong
build/r-tp0.exe --send "text Hello"    # the words are joined by one space; quotes keep the rest as it is
```

`--send` connects to the running app, sends the command and prints the reply. It must be the first argument (or come
right after `--ipc-port <n>`); everything after it is the command. A reply starts with `ok` or `err <why>`, and the
exit code says which: 0 `ok`, 1 `err`, 2 no app runs. The app is single-instance: a second copy finds the port taken,
has the running one show its settings window (`settings show`) and exits with code 3. If the port is taken by
something else (R-TP0 of another Windows user signed in, whose token it lacks, or a program that never answers within
20 s), it says so in a message box and exits with code 4. `--version`, as the first argument, prints `R-TP0 <version>`
without starting the app.

**Several copies.** `--ipc-port <n>` runs a copy on another port, beside the one on 47800, and
`--ipc-port <n> --send <command>` talks to it: one copy per port. Off the default port the app registers no global
shortcuts and shows no tray notifications, so test copies never clash or make a sound (the `shortcut` and `tray`
commands still work), and it keeps its own `ipc-token-<n>`, `run-<n>.log` and `crash-<n>.dmp` in
`%LOCALAPPDATA%\R-TP0`. Give each copy its own `--settings-dir` (and `--models-dir` if it downloads).

**Security.** A connection first sends `token <hex>`, the token the running app wrote to
`%LOCALAPPDATA%\R-TP0\ipc-token`, which only the same Windows user can read; a wrong token gets `err bad token` and
the connection is closed (cleanly, so that reply always arrives). A connection that hasn't sent its token within 3 seconds is refused the same way, and one that sends a line longer than 64 KB is closed at once. `--send` and the tests (`core/tests/app_test.h`,
ipc_send()) do this for you. `--send` says `err no running instance` (exit code 2) only when nothing listens on the
port; an app that closes the connection without a reply gives `err the app closed the connection without a reply`.
The port listens on the loopback address only.

While the app starts, a command that needs what isn't there yet (the windows, the plugins, or the tray at the end of
the start) replies `err still starting`; once the app quits, every command replies `err app is closing`. A name the
app doesn't know gets `err unknown command: <name>`, and a wrong argument `err usage: <the command's usage>`.

**Developer flags.** `--debug` adds the debug window (the Log page, `debug`, `debug-log-has`; the app tests start with
it). `--dpi <n>` lays the app out as at that DPI on any screen (`--dpi 144`: 150 %), for screenshots; Windows still
draws its own control parts at the real scaling. `--compat win10` takes the Windows 10 paths on any Windows (Segoe UI, Segoe MDL2 Assets, a flat square frame), for a Windows 10 screenshot. `--slow-devices <ms>` makes every listing of the audio devices, and opening and closing one, take that much longer, as with a slow Windows audio service. `--lang <language>` shows the texts in that language for this run (also from `languages\<language>.ini` in the settings folder), and `--lang long` in longer English, to test layouts (see @ref texts "Texts"). `--settings-dir`, `--plugin-dir`, `--models-dir` and `--catalog-url`
point the app at test folders and a test server. The first run (issue #81) opens by itself at the first start only
without `--settings-dir`, so tests and tools never get it; `--first-run` opens it anyway.

## Commands

**The app**

| Command | Reply, what it does |
|---|---|
| `ping` | `ok pong` |
| `help` | every registered command's usage, sorted by name: `ok <usage> \| <usage> \| ...` |
| `version` | the app's version: `ok <version>`, e.g. `ok 1.0.1` |
| `state` | the subtitle window: `ok visible=<0\|1> topmost=<0\|1> rect=<x>,<y>,<width>,<height> settings=visible\|hidden text=<its text>` (the text is last, as it may hold spaces) |
| `pill [state\|end\|clear\|info <text>\|warning <text>\|progress <0..1> <text>]` | the message pill above the subtitle, the app's own messages, never sent to an output: `ok none`, or `ok kind=<info\|progress\|warning> text=<text> [progress=<n>%] shown=<0\|1> height=<px>` (shown=0: hidden while one of the app's windows is in front, which shows the progress itself; height: its last drawing's, which follows the subtitle's size when that is under 16 px). Info goes after 8 s (4 s for the short ones), a warning after 15 s; progress stays until it ends. A short message over progress doesn't end it, and info doesn't replace a warning under 4 s old. `pill <kind> <text>` shows one, `end` ends the progress, `clear` everything (tests, screenshots) |
| `quit` | closes the app (after the reply) |
| `log-level [trace\|debug\|info\|warn\|error\|off]` | reports or sets the log level: `ok log-level=<level>`; `trace` also saves each clip as a WAV |
| `verbosity [0-3]` | reports or sets how much each line shows: 0 the message, 1 + time and level, 2 + tags, 3 + file:line; `ok verbosity=<n>` |
| `crash [cpp]` | crashes on purpose (an access violation, or `cpp`: an uncaught exception), to test the crash handler |

**The subtitle**

| Command | Reply, what it does |
|---|---|
| `text <text>` | shows the text; `\n` starts a new paragraph |
| `result <partial\|final\|clear\|paragraph\|late\|restart\|sure=<0-1>, joined by +> [text]` | a result as if an engine made it, through every output that's on; `sure=` is its certainty (unknown if left out), e.g. `partial+sure=0.3`; `late` marks text said before listening stopped |
| `get <key>`, `set <key> <value>` | the subtitle's style: `font`, `font_size`, `text_color` (`#RRGGBB` or `#RRGGBBAA`), `text_border` (`true`/`false`), `text_border_width`, `background_border_color` ... (`core/src/rty/core/render.h`: INT_FIELDS with their ranges, COLOR_FIELDS, BOOL_FIELDS); `linger_ms` is the time without new text after which the oldest sentence goes, `0` never, or `-150` to `-300` a reading speed in words a minute (each sentence stays for its words, longer for unsure ones, see `unsure_middle` and `unsure_steepness`, 1.5 to 20 s); `sentences` `0` keeps as many as fit |
| `subtitle [place <x> <y> <width> \| hit <x> <y> \| under <x> <y>]` | moves it, or asks what a point hits (a button shown in full under the cursor: `move`, `settings`, `eye`; out of move mode `through`: the click goes to the game below; in move mode `move`, `left`, `right`, `none`); `under`: the class of the window a click there reaches (`rty-subtitle` only in move mode; `other:<class>` for another program's window, such as another copy of R-TP0). No argument: its place (`x`, `y`, `width`, `height`), `editing` (move mode), `highlight` (move mode, mouse over it: its frame is lit in the Windows accent color), `buttons` (`hidden`, `fading`, `shown`), `hot` (the button under the cursor or `-`), `side` (`right` or `left`: where the buttons sit beside the box, left only at the screen's right edge), `through` (click-through now), `noactivate` (a click never activates it), `box` (the drawn box's left and right edge in the window, `<left>-<right>`), `keys` (move mode holds Esc and Enter; 0 out of move mode, or when another app has one), then `anchor_x` and `anchor_y` (see `subtitle drag`) |
| `subtitle move\|done\|cancel\|reset`, `subtitle key enter\|esc` | move mode, as the Subtitles page's Move (or the tray's "Move subtitles") starts it: a dashed frame, Done and Reset in a bar under the subtitle; `done` keeps the place, `cancel` puts it back where move mode began, `reset` puts it at its first place (saved at once outside move mode); `key` as if Enter (Done) or Esc (cancel) were pressed, through the hotkeys move mode holds (the real keys are hotkeys only while move mode is on); `subtitle idle` as if move mode had been left untouched 30 s (it cancels); each replies as `subtitle` |
| `subtitle hover [move\|settings\|eye]`, `subtitle leave` | as if the mouse came over the subtitle (on a button) until `leave`: the buttons come 500 ms later with their icons dimmed, the one under it in full; while the subtitles are hidden only the eye's spot counts |
| `subtitle click\|press\|release <move\|settings\|eye>` | a click on a button, or its two halves: `ok clicked`, `ok pressed`, or `ok ignored` (a dimmed one, still fading, or released off the pressed button) |
| `subtitle tip <move\|settings\|eye>` | a button's tooltip text |
| `subtitle drag <x> <y> [free]`, `subtitle drop` | a drag's step that would put its top left there (it snaps to the anchor lines unless `free`, as with Alt held), then the drag's end (saves); `subtitle` reports `anchor_x`/`anchor_y`: `<line>:<start\|center\|end>` or `free` |
| `tray` | the tray icon's state: `ok badge=<none\|update\|warning\|error> tip=<tooltip> balloon=<the last notification>`. One badge at a time, error (R-TP0 can't listen) > warning > update; it stays until its cause is fixed, even with Home's bar closed. Tooltip `R-TP0: listening`, `R-TP0: off`, `R-TP0: <the problem's title>` or `R-TP0: version <v> is out` |
| `tray update <version>\|none`, `tray icon <path.png>` | as the update check (#115) would say a new version is out (`none`: it isn't); saves the icon as it shows, at the small icon size |
| `tray menu` | its menu as it is now, entries joined by ` \| `: `-` a separator, `[x]` checked, `(o)` the chosen one of several, `*...*` the default, `~...~` greyed out, `(<keys>)` after an entry its shortcut, `Use R-TP0 for > [...]` a submenu, its entries joined by `, `; `tray menu <id>` picks an entry (`problem`: the problem's line at the top, opens Home with its bar; `update`: "Update to …", opens About and help; `listen`, `subtitle`, `move`, `setup:<id>`, `settings`, `debug`, `report`, `quit`; not a greyed-out one), `tray menu open`/`close` opens or closes the real menu (for `screenshot menu`) |
| `tray open` | as a double-click on the icon: opens the settings window |
| `firstrun [state\|show\|next\|back\|skip\|pick <n>\|choose <key> <value>\|cancel]` | the first run's window (issue #81): shows it at Welcome, presses Next (Get started, Finish), Back or Skip setup, picks the step's n-th card (from 1; on What do you want to do? a card applies its setup at once, Something else changes nothing), sets a drop-down of the Languages step (the engine's setting `key`, e.g. `choose language ja`), or presses the Model step's Cancel. On the Model step Next downloads the picked model if it isn't on disk (the step stays, showing it); the state adds `model=<name>`, `downloading` and the advice as `info=`; on Try it, `start=waiting` while the model downloads. The Languages step is left out with an engine that has no language settings, the Model step with one that has no catalog. Replies with its state: `ok visible=<0\|1> step=<n>/6 title=<title> \| buttons=<shown buttons> \| <rows, as the settings pages describe them>`, on a step of cards `\| picked=<n>`, on Sound `\| meters=<how many sources are metered>` (the outputs at once, a microphone only once picked), and on Try it `\| summary=<its Ready line> \| start=on\|waiting`. Finish and Skip setup set `[app] first_run=done` |
| `screenshot <subtitle\|settings\|debug\|picker\|anchors\|pill\|menu\|buttons\|preview\|firstrun\|movebar\|report\|inplace> <path.png>` | saves a window as PNG (a Windows path); `inplace`: the subtitle and its buttons as they sit on the screen; `firstrun`: the first run's window; `report`: Report a problem's window; `movebar`: Done and Reset under the subtitle in move mode; `anchors`: the lines shown during a drag; `pill`: the message pill, with its transparency; `menu`: an open tray menu; `buttons`: the buttons on the subtitle as they show now, with their transparency; `preview`: the Subtitles page's preview of the subtitle over a plain scene (560 × 200 at 100 %) |

**The settings window**

| Command | Reply, what it does |
|---|---|
| `shell` | what the settings window was made with: `ok text_font=<family> \| icon_font=<family> \| frame=mica\|flat` (Segoe UI and Segoe MDL2 Assets and a flat frame on Windows 10 or with `--compat win10`) |
| `settings [show\|hide\|close]` | shows, hides or toggles it; `close` as its close button (it hides, and the first time the tray says R-TP0 still runs). Replies `ok settings=visible\|hidden cues=hidden\|shown`: the focus ring shows only after keyboard use, and opening the window hides it again |
| `settings-focus` | the control the keyboard is in, by its text (the name a screen reader says), and whether it's inside the visible part of its page: `ok focus=<text> \| in_view=0\|1` |
| `settings-key <down\|up\|tab\|esc\|back\|enter\|ctrl+f\|ctrl+e>` | a key press in the focused control, as if typed (it shows the focus cues); `ctrl+f` and `ctrl+e` put the keyboard in Find a setting |
| `find <text>`, `find`, `find clear` | Find a setting, as if typed into its box (`clear` empties it): `ok <n> <name> (<place>) \| ... <footer>`, the hits as the list shows them (`Sound ("mic" · Home › What to listen to)`), then its last line; `ok 0 No settings match ...` when nothing does |
| `find open <n>` | opens the n-th hit (from 1), as Enter or a click: its page, the advanced settings on if it's one, its row scrolled to and flashed: `ok <page> row=<n>` |
| `find focus` | whether the keyboard is in the box: `ok focus=box\|elsewhere` |
| `settings-page [<name>\|next\|prev\|back\|up\|path\|list]` | reports (`ok page=<id>`) or opens a page by its ID, its English name in lowercase (`home`, `subtitles`, `listening`, `where subtitles go`, `speech model`, a plugin page's title such as `hello world`), or by its path (`subtitles › hello world`); the old `speech detection` opens Listening. Opening a page is remembered for `back` (← Back, Alt+←, the mouse's back button); `up` opens the page's parent as the link in its path does; `next`/`prev` step through the six navigation entries as Ctrl+Tab/Ctrl+Shift+Tab; `path` gives `ok path=<path> \| back=on\|off \| from=<plugin> <version>` (`from=-` for the app's own pages); `list` every page's ID, joined by ` \| `, each navigation entry followed by the pages under it |
| `settings-control <key> [<value>]` | reads a control on the Subtitles page (a style key: `font`, `font_size`, `text_color`, ...), or sets it as the user would; a value the control can't take (past a slider's end, not one of a drop-down's steps) is an `err` |
| `debug [show\|hide]` | the debug window (only with `--debug`, else `err`): shows, hides or toggles it: `ok debug=visible\|hidden` |
| `debug-log-has <text>` | `ok` if the debug window's Log page shows the text (only with `--debug`) |
| `theme [<id>]` | reports or picks the theme: `system` (Light or Dark, following Windows), `light`, `dark` or a theme file's name; `ok theme=<id> name=<name> dark=true\|false`; kept in settings.ini's `[app] theme` |
| `themes` | every theme offered, `id=Name`, the picked one as `*id=Name*`: Follow Windows, Light, Dark, then the theme files (the settings folder's `themes\`, each plugin's `themes\`) |
| `subtitle-style [<id>]` | reports or picks the subtitle style: `theme` (From the theme), `classic`, `outline`, `contrast`; `ok subtitle-style=<id>`, `custom` once a detail was changed by hand. "From the theme" follows the theme while it's unchanged. Kept in `[app] subtitle_style` |
| `subtitle-styles` | the styles offered, `id=Label`, the one in use as `*id=Label*`; `custom=Custom` only while it's in use |
| `picker open <color key>\|mode [hsv\|hsl\|rgb]\|type <field\|a\|hex> <text>\|click <x> <y>\|state\|ok\|cancel` | drives the color picker of the Subtitles page: `open` it for a color key of `get`, switch its mode, type into one of its fields, click at a point in it; `state`, `type`, `click` reply with its state, `ok` and `cancel` close it |
| `shortcut <name>` | as if the shortcut's keys were pressed (`debug` = show/hide the settings window, `listen`, `subtitle`, `clear`): `ok <name>` |

**Plugins and outputs**

| Command | Reply, what it does |
|---|---|
| `plugins` | every plugin found, joined by ` \| `: `<name> <kind> <version>` (kind: `engine`, `output`, `detector`, `denoiser`), or `<file> REJECTED <why>` |
| `plugin-setting <plugin> <key> [<value>\|--type <text>]` | reads or sets a field on a plugin's page, as the page would: `ok <key>=<value>`; `--type` types the text into the field's box and leaves it, as a user would (a number box takes its number only then, and shows the value in use again if the text isn't valid): `ok <key>=<value> box=<what the box shows>` |
| `plugin-field <plugin> <key>` | how a field is described (`type`: text, int, bool, choice, color, hotkey, folder or file): `ok type=.. \| label=.. \| description=.. \| group=.. \| unit=.. \| style=number\|slider \| depends_on=.. \| primary=0\|1 \| advanced=0\|1 \| choices=a;b \| labels=A;B \| filter=..` |
| `plugin-info <plugin>` | a loaded plugin's plain name, description and icon: `ok display_name=.. \| description=.. \| icon=E8BD` |
| `advanced <plugin> [on\|off\|bottom]` | the page's "Show advanced settings", `bottom` scrolls to the page's end; `subtitles` for the Subtitles page: `ok advanced=on\|off` |
| `keys <plugin> <key>` | a shortcut's "Change", as if clicked: its key chips take the next keys and the button says Cancel: `ok capturing button=Cancel` (`settings-key esc` cancels, `back` clears) |
| `dropdown <row>` | how the drop-down on a row (its label, any case) of the settings page shown is drawn: `ok box=<height> item=<list item height> visible=<items before the list scrolls> owner-drawn\|native picked=<its text>`, heights at 100 % |
| `scroll <row\|top\|bottom>` | scrolls the settings page shown so a row (its label, any case) is at the top, or to an end, for screenshots of what's below the fold: `ok scrolled=<row>` |
| `warning [set <id>\|<title>\|<text>\|<action>[\|<details>] \| clear <id> \| click \| close \| details]` | the current warning (`ok <id> \| <title> \| <text> \| <action>` or `ok none`), shown on Home's bar until it's fixed, red for `listen` and `model` (R-TP0 can't listen), yellow for the rest; `set` and `clear` as the app does (`details`: the technical reason, folded under the bar's "Details"), `click`, `close` and `details` press the bar's button, ✕ and "Details" (`page home` then adds `details: <text>`) |
| `page <plugin\|home\|speech model\|subtitles\|outputs>` | the rows the plugin's page (or Home, Speech model, Subtitles, "Where subtitles go") shows now, top to bottom: `ok <group> › <label>: <controls> \| ...`; a nested row starts with two spaces, and an `info: ...` line first says what a bar on the page says and which buttons it has; controls are `toggle`, `dropdown`, `slider`, `edit`, `number`, `area`, `text`, `path`, `button`, `accent` (the page's main button), `link`, `radio`, `keys`, `expander`, `badge`, `drawn` or `control`, and a row may have none; on Subtitles, `block: <name>` for the preview and `cards: A* \| B` for the style cards (`*` the picked one) |
| `dialog-check` | makes a folder dialog on the dialogs' own thread without showing it: `ok dialog=made\|failed thread=sta main=mta\|none`; the main thread must not be `sta`, or a lost audio device can't be reopened |
| `about [link <name>\|autostart [on\|off]\|details\|copy\|run-setup]` | the About and help page: no argument, its rows as `page` lists them; `link <whats-new\|guide\|notices\|log-folder>` where that link leads (it opens nothing); `autostart` reads or sets Start with Windows (`ok autostart=on\|off`; with `--settings-dir` a test key, never Windows' Run key); `details` what Copy details copies, its lines joined by ` \| `; `copy` copies it to the clipboard as the button does, and replies with the line the page then shows; `run-setup` presses Set up again's Set up button (opens the first run) |
| `report [show\|close\|type "<text>"\|expand on\|off\|copy\|url ["<text>"]]` | the Report a problem window: no argument (and after `show`, `type`, `expand`, `copy`), `ok visible=0\|1 continue=on\|off \| <its rows as page lists them>` (`continue` also says whether Copy the report can be pressed; the line under the buttons, when there is one, is the last row); `show` opens it empty with the details folded, `type` fills What went wrong, `expand` opens or folds What's sent with it, `close` is Cancel. `copy` is Copy the report: it puts What went wrong and the details on the clipboard under their headings, whole, and the line under the buttons says "Copied. …" until the text changes; while the link can't hold it all, that line says so (and, once copied, "Copied, all of it. …"). `url` is the URL Continue on GitHub would open (it opens nothing); `url "<text>"` makes one for that text without the window: the bug form (`template=bug.yml`) with `title` (the first line, at most 80 characters), `version`, `what` and `details` (Copy details' text, Home's open warning on top) filled in by field id, percent-encoded, at most 6144 characters (the settings are cut first, ending in "(settings shortened)") |
| `plugins-page [info\|advanced on\|off\|toggle <output> on\|off\|link <name>]` | the Plugins page: no argument, its rows as `page` lists them (`intro: ...` first); `info` the error bar for plugins that didn't load, its lines joined by ` \| `; `advanced` shows or hides Details; `toggle` switches an output as its row's toggle does; `link <plugin\|theme:<name>\|folder>` where that row leads (a settings page's ID, or the plugins folder; it opens nothing) |
| `translation [off \| <translator plugin> <language> [model file]]` | the translation stage (#87): with no argument how it's doing; with a translator and a language (`de`) it translates every settled sentence in another language from then on, loading the model file if one is given; `off` stops it. It starts off. Replies `ok state=<off\|loading\|ready\|load-failed\|needs-authorization> target=.. translated=<n> failed=<n> last_ms=<time of the last one> why=<what went wrong>` |
| `plugin-test <engine or translator>` | loads and runs an engine once on a second of silence, or has a translator translate "Hello" from English into German with one sentence before it: the whole ABI round trip: `ok results=<n> flags=<n> language=.. text=..`, or `ok text=.. why=` (`err text= why=..` when the translator gives none) |
| `outputs` | every output: `ok <name> <version> <status> \| ...` |
| `output <name> on\|off` | turns an output on or off, as its switch on "Where subtitles go" does: `ok <name> <status>` (`err` if it didn't take) |
| `setups` | every ready-made setup (issue #80), in the order the app shows them: `<id> <name>: <description>`, `*` before the one in use; `custom` (My own settings) is last |
| `setup [<id>]` | the setup in use (`custom` when the settings match none); with an id, applies it (source, outputs, detection; Meetings and calls also turns on Saving) and replies with the one in use after |
| `home-setup` | what Home's "Use R-TP0 for" shows now (`ok Games and videos`), as drawn, without working it out again: it must always match `setup` |

**Audio and engines**

| Command | Reply, what it does |
|---|---|
| `devices` | every sound source, as `<driver>: Output: <name>` or `<driver>: Microphone: <name>` (`WASAPI`, `DirectSound`, `MME`), then the local models as `model: <name>` and the downloadable ones as `download: <name>`, each after ` \| ` (so the reply starts `ok \| `) |
| `models` | every engine's model catalog and the graphics card, one JSON line: `ok {"gpu":{"name","total_bytes","free_bytes"} or null,"models":[{"engine","name","download_bytes","vram_bytes","license","on_disk"}]}`. `vram_bytes` is the graphics memory the model needs while transcribing (measured, issue #21); `free_bytes` is what Windows lets this process still use |
| `fetch [state]` | the model download: `ok idle`, `ok downloading <model>: <n>% of <MB> MB, <rate> MB/s, about <time> left` (`starting` before the first bytes), `ok done <model>, verified (SHA-256)`, `ok cancelled`, `err <why>` |
| `fetch start <model>`, `fetch cancel` | downloads a catalog model by its name (`echo-tiny`; listening isn't started): `ok downloading <model>`; or cancels the download: `ok cancelled` (what it got stays, as `<file>.part` and its record `<file>.part.json`: the next `fetch start` goes on there, or starts over if it can't and says why on the pill; it's removed once another model is in, or at a start of the app after 14 days without a download of it) |
| `model <engine> <model path>` | loads a model: `ok loaded` |
| `transcribe <engine> <audio file>` | runs a file through the engine as one clip: `ok language=.. text=..` |
| `detect <engine> <audio file>` | runs a file through the whole pipeline, detector included (as r-tp0-bench does): `ok clips=<n> alarm_cells=<alarms>/<cells> delay=<ms>ms`, then per clip ` \| <start>s +<length>s speech=<ms>ms[ cont]: <text>` (`cont`: the clip goes on in the next) |
| `live start <engine>\|stop\|state\|heard\|lose\|feed <audio file>` | the live pipeline; each but `heard` replies with its state: `stop` answers at once, and what was said before it is still transcribed as late text, which `heard` and the subtitle leave out (#175); `heard` returns the text since the last call, `lose` acts as if the device was unplugged, `feed` hears a file as if the device had played it, without a sound; `state` ends with `wait_p50` / `wait_p99`, how long audio waited from its arrival until the detector was done with it (ms, last 1000 feeds) |
| `capture start [<source>]\|stop\|take <engine>\|save <wav>` | records the default output, or a source as `devices` lists it (`ok recording <device>`), then transcribes (`ok seconds=<s> peak=<0..1> text=<text>`) or saves it (`ok seconds=<s>`); `take` and `save` hand over what was recorded since the last `take` or `save`, and the recording goes on |
| `play <audio file>\|stop` | plays a file on the default output, aloud: `ok playing=<0\|1>` |

## Results: listening and proxying {#ipc_results}

A connection can stay open and get results instead of sending commands. After the token, it sends one of:

| Command | What the connection gets |
|---|---|
| `results listen` | `ok`, then every result the outputs get, one JSON line each; it sends nothing back. Any number may listen. |
| `results proxy [timeout_ms]` | `ok`, then every result *before* the outputs get it, with an `id`; it answers each one. One at a time: a second gets `err a proxy is already connected`. `timeout_ms`: 1 to 60000, default 1000. |

A result line:

```json
{"id":1,"text":"Hello.","flags":["final"],"language":"ja","confidence":0.9,"start_ms":1200,"end_ms":2400}
```

A translated result (#87) also has `original`: the words as said, in `language`. `flags` holds `partial`, `final`, `clear`, `paragraph`, `late` (said before listening stopped: for records, not for live display) and `restart` (with `clear`: the stream's times start over; see rty::models::ResultFlags); `confidence` is -1 if
unknown; `id` only goes to a proxy. While someone talks a `partial` result comes about every second, each in place of
the one before; it also has `unsure`: 0 not known, else 1 to 255, how much the text changed since the previous update
of the same clip (a moderate sign of what still changes, and not how sure the engine is). A proxy answers each result
with a JSON line holding its `id`:

- `{"id":1}` passes it on as it is;
- `{"id":1,"text":"Hallo."}` passes it on changed: any field it gives replaces the result's, the rest stay;
- `{"id":1,"drop":true}` drops it: no output gets it.

A result the proxy doesn't answer within `timeout_ms` goes on unchanged, and a late answer to it is ignored. When
the proxy disconnects, results go straight to the outputs again. With nothing connected nothing changes: results go
straight to the outputs. The streams are served by `core/src/rty/app/ipc_results.cpp`, each on its connection's own
thread, so they never block other commands.

**From Python:** `tools/results/r_tp0_results.py` (standard library only) does the token and the protocol:
`listen()` yields each result as a dict, `proxy(handler)` passes each through `handler`, which returns the result,
changed or not, or `None` to drop it. Two examples beside it: `uppercase_proxy.py` (final results in upper case,
"uh" and "um" dropped) and `word_transcript.py` (a listener that writes the transcript into a Word document made
from your own .docx or .dotx template, with python-docx). Run them on Windows, next to the app: WSL's network
can't reach the app's loopback port.

## Adding a command

Commands run on the UI thread through the command dispatcher (`rty::app::commands::Dispatcher`,
`core/src/rty/app/commands.h`, #281); the listener thread (`core/src/rty/app/ipc.cpp`) only passes lines through,
and sends each reply as one line (a line break as `\n`). A module registers its own commands next to its code:

```cpp
dispatcher.add({"tray", "tray [open | menu [<id> | open | close] | update <version>|none | icon <path.png>]",
                Stage::Tray, [hwnd](const std::string& arg) { return tray_command(hwnd, arg); }});
```

- **name**: the line's first word. Registering a taken name fails (`add()` returns false).
- **usage**: the whole command, as `help` lists it; when `run` returns `rty::app::commands::USAGE`, the reply is
  `err usage: <usage>`. Write it once, here, next to the parser, so the two can't drift.
- **needs**: the start stage the command needs: `Window` (the windows exist), `Plugins` (the plugins, outputs and
  pipeline are loaded) or `Tray` (the start is done: the tray, the first run, Report a problem). Before it the reply
  is `err still starting`, and once the app quits `err app is closing`: don't check for null pointers yourself.
- **run**: gets the rest of the line after the name and one space, and returns `ok ...` with what a test needs to
  check, or `err <why>`.

Add an `app` test that uses it (see @ref testing "Testing"), and a row on this page: the `ipc_docs` test
(`tools/check_ipc_docs.py`) fails for a registered command without one. It finds commands by that form, a name
followed by a usage that starts with it.

A module registers its commands next to its code, in a `register_..._commands(rty::app::commands::Dispatcher&, ...)`
that `register_commands()` in `main.cpp` calls. If a command needs something the dispatcher doesn't offer, extend the
dispatcher (with its test) rather than working around it.
