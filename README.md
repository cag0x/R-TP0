<h1 align="center">
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/readme/banner-dark.webp">
  <img src="assets/readme/banner-light.webp" width="100%" alt="R-TP0: live subtitles for everything your PC plays">
</picture>
</h1>

<p align="center"><b>Somebody speaks Russian, Turkish or Japanese in a game, a call or a video. You read it in English, live on your screen.</b><br>
It understands about 99 languages and runs on your own PC, not in a cloud.</p>

<p align="center">
  <a href="https://github.com/cag0x/R-TP0/releases"><img src="https://img.shields.io/badge/Download_for_Windows-0067C0?style=for-the-badge&logo=windows&logoColor=white" alt="Download R-TP0 for Windows" height="44"></a>
  <br>
  <a href="https://github.com/cag0x/R-TP0/releases"><img src="https://img.shields.io/github/v/release/cag0x/R-TP0?include_prereleases&display_name=release&label=newest" alt="Newest version"></a>
  · Free and open source · Windows 10 and 11
</p>

<p align="center">
  <img src="https://raw.githubusercontent.com/cag0x/R-TP0/docs/readme-assets/ship.jpg" width="100%" alt="A close view of two people in dark, shiny space costumes, without their faces. The subtitle says: Is the ship going to the left a little bit? What ship brother?">
</p>

<p align="center">
  <img src="https://raw.githubusercontent.com/cag0x/R-TP0/docs/readme-assets/tv.jpg" width="515" alt="A TV studio with blue and orange lights: a person in a dark suit walks in, seen from the waist down. The subtitle says: They found a worthy opponent. Welcome to the studio The 12th world champion in chess The international grandmaster">
  <img src="https://raw.githubusercontent.com/cag0x/R-TP0/docs/readme-assets/friends.jpg" width="308" alt="A white uniform with a black tie and many medals, seen from the collar down. The subtitle says: Dear friends!"><br>
  <sub>Real screenshots: Turkish and Russian, translated live by R-TP0 (<a href="#license">about the pictures</a>)</sub>
</p>

## Why R-TP0

- **It works with any sound.** A game, VRChat, a call or a video: if you hear it on your PC, R-TP0 can too.
  Or pick your microphone.
- **It translates.** People speak Russian, Turkish or Japanese, and you read English. Or read what they said in their own
  language.
- **It's private.** No account, no cloud, no ads. Your own PC turns the speech into text, and what's said
  stays on it, unless you send it to the VRChat chatbox yourself.
- **It's free.** No subscription, and the code is open (MIT).
- **It stays out of your way.** The subtitles never take the focus from a game, and clicks go through them.
- **It looks the way you like.** Choose the size, font, colors and place.

## Install

1. Click **Download for Windows** above. On the page that opens, under **Assets** of the newest version, click
   `r-tp0-<version>-setup.exe`.
2. Open the downloaded file. It installs for you only, so it doesn't ask for an administrator password.
3. **"Windows protected your PC"?** Click **More info**, then **Run anyway**.

   Windows shows this for new programs that aren't signed with a paid certificate yet. It doesn't mean something is
   wrong.

You'll find R-TP0 in the Start menu. Rather not install anything? The `.zip` on the same page is the same program:
unpack it anywhere and open `r-tp0.exe`.

## First start

1. Start R-TP0 from the Start menu. The window **Set up R-TP0** opens and asks what you want to do, where the voices
   come from and which languages.
2. At **Pick the speech model**, click **Download**, then **Next**. The model is what understands speech, and
   R-TP0 picks one that suits your PC. **Balanced** is 181 MB; it's downloaded once and stays on your PC.
3. At **Try it**, the last step, press **Start** and play a video with speech. Subtitles appear at the bottom of your
   screen.

Skipped the setup? Open the settings and press **Start** on **Home**: the speech model is downloaded first. To go
through the setup again, open **About and help** and press **Set up** next to **Set up again**.

<p><picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/readme/setup-dark.png">
  <img src="assets/readme/setup-light.png" width="440" alt="The window Set up R-TP0, first step: Subtitles for everything you hear">
</picture></p>

## Every day

R-TP0's icon is in the taskbar corner, next to the clock (it may be under the **^** arrow). Double-click it, or press
**Ctrl+Alt+U**, to open the settings. To start or stop listening later, use the button on **Home**, press
**Ctrl+Alt+L**, or right-click the icon.

<p><picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/readme/home-dark.png">
  <img src="assets/readme/home-light.png" width="720" alt="The settings window on Home: R-TP0 is off, with its Start button; what R-TP0 is for, the sound and the languages">
</picture></p>

Closing the settings window keeps R-TP0 running. To quit, right-click its icon and choose **Quit R-TP0**.

| Press | To |
|---|---|
| Ctrl+Alt+U | open or close the settings |
| Ctrl+Alt+L | start or stop listening |
| Ctrl+Alt+S | show or hide the subtitle |
| Ctrl+Alt+X | clear the subtitle |

You can change them on the **Shortcuts** page. They work while a game is in front, too.

<details>
<summary><b>Move or hide the subtitle</b></summary>

Rest the mouse on the subtitle and three buttons appear beside it: **Move**, **Settings** and an **eye**
that hides the subtitles (the same as **Subtitles on screen** in the icon's menu). Hidden, the eye stays in that
corner to bring them back. The subtitle never takes the focus from a game, and a click anywhere else on it goes
through to the game.

To move the subtitle, press **Move** on the subtitle, on the Subtitles page, or right-click the R-TP0 icon in the
taskbar corner and pick **Move subtitles**: drag it where you want it, drag its left or right edge to make it wider or narrower, then
press **Done** or Enter. Esc puts it back where it was; **Reset** puts it at its first place. Left untouched for 30
seconds, it goes back where it was.

</details>

## More things it can do

- **Subtitles in the spoken language:** set **Show subtitles in** to **The spoken language** on **Home**.
- **VRChat chatbox:** shows the subtitle above your avatar. Turn it on under **Subtitles > Where subtitles go**,
  and in VRChat turn on OSC once: Action Menu > Options > OSC > Enabled.
- **Save to a file:** writes what was said to a folder you choose, as text or as subtitles for a video. Turn it on
  under **Subtitles > Where subtitles go**, then press **Ctrl+Alt+R** to start and stop saving. In subtitle files each
  sentence is a line of its own. When several were said without a pause, their times are estimates.
- **Follows your headset:** unplug it and R-TP0 waits, then carries on when it's back.

## What your PC needs

- Windows 10 or 11.
- A graphics card (NVIDIA, AMD or Intel). Without one it still works, but slowly.

| Speech model (as the app lists it) | Download | Graphics memory (about) | |
|---|---|---|---|
| Fast | 57 MB | 0.3 GB | for older PCs |
| Balanced (the usual choice) | 181 MB | 0.5 GB | good for most games and videos |
| Accurate | 514 MB | 0.9 GB | fewer mistakes, needs a good graphics card |
| Most accurate | 1031 MB | 1.6 GB | needs a strong graphics card |

A game needs graphics memory too, so pick a model that leaves it enough. If you don't see the subtitles over a game, set
the game to borderless or windowed in its display settings.

## Your privacy

R-TP0 hears only what you choose. Your own PC turns the speech into text, and everything stays on it. The one exception is
the VRChat chatbox: if you turn it on, the subtitles go to VRChat, where other players can read them.

The only thing R-TP0 downloads is the speech model, once. There are no ads, accounts or usage statistics.

## Mistakes in the subtitles

The subtitles come from OpenAI's Whisper, a speech recognition model. Like any such model it makes mistakes: it can
mishear words, translate wrongly, or show text nobody said, especially with noisy or very short sounds. Use the
subtitles as a help, not as an exact record of what was said.

## Help and uninstalling

- **Something went wrong?** **Report a problem** (in About and help, or in the menu of R-TP0's icon in the taskbar
  corner) asks what went wrong and shows what's sent with it: version, Windows, graphics card, plugins, settings.
  Never what was said, your files or your devices' names, and never the log. GitHub then opens with the
  [bug report](https://github.com/cag0x/R-TP0/issues/new/choose) filled in, and you can still change it there. Issues
  are public, and you need a free GitHub account. No account? **Copy the report** copies all of it, for someone with an
  account to post for you. **Copy details** in About and help copies the details alone, for a forum or a chat.
- **Uninstall:** Windows **Settings > Apps > Installed apps**, find R-TP0, **Uninstall**. To delete your settings and
  speech models too, tick **Settings and speech models**. Transcripts you saved in Documents always stay.
- Where things are: settings in `%APPDATA%\R-TP0`, speech models and logs in `%LOCALAPPDATA%\R-TP0`.

---

## For developers

R-TP0 is open source (MIT) and made of plugins: speech engines and outputs are DLLs you can write yourself.

- **[Documentation](https://cag0x.github.io/R-TP0/)**: getting started, writing a plugin, the plugin reference,
  architecture, testing, driving the app over IPC, the texts users see and their translations, debugging, releasing.
- **Build:** Linux or WSL, cross-compiled with MinGW: `./bootstrap.sh --install && make setup && make build`
  ([getting started](https://cag0x.github.io/R-TP0/)).
- **Contribute:** [CONTRIBUTING.md](CONTRIBUTING.md) (fork, branch from `dev`, scoped commits).
  Security problems: [SECURITY.md](SECURITY.md).
- **License:** [MIT](LICENSE); see [License](#license) below.

## How this project uses AI

Being open about this matters, so here is exactly how AI is involved.

**In the app:** speech recognition and translation are done by OpenAI's Whisper, a machine learning model that runs
on your own computer (see [Mistakes in the subtitles](#mistakes-in-the-subtitles)). By default a second, much smaller
model, Silero VAD, finds where people speak; it runs on your computer too.

**In making it:** most of the code, tests, tools, commit messages and this README were written by
[Claude](https://www.anthropic.com/claude) (Anthropic's AI model, through Claude Code), working under the direction of
the maintainer:

- **The maintainer** decides what to build and how: the features, the design (for example the CFAR speech detection
  and the subtitle behaviour), the licensing, and what is good enough. They review every commit and test the app on
  their own hardware.
- **Claude** writes the code and tests to that direction, runs the builds and tests, debugs, researches libraries,
  datasets and licenses, and proposes designs for the maintainer to accept or change.
- Commits made with Claude carry a `Co-Authored-By: Claude` line, so the history shows which work involved AI.
- Claude's working notes (design notes and plans) are kept outside the repository.

AI-written code can contain mistakes that look plausible. The project counts on tests, review and real use to catch
them; if you find a problem, please open an issue.

## License

MIT, see [LICENSE](LICENSE).

Third-party code (git submodules): whisper.cpp and ggml (MIT), llama.cpp (MIT, for `r-tp0-bench` only), miniaudio (public domain or MIT-0), inih
(BSD-3-Clause), libcurl (curl license, MIT-like); in the transcriber plugin, nlohmann/json (MIT), inja (MIT) and
miniz (MIT); for the tests only, Unity (MIT). Built into the silero plugin: the Silero VAD voice model (MIT). Every
program includes the MinGW-w64 runtime. Their license texts are in `THIRD_PARTY_NOTICES.txt`, next to `r-tp0.exe`.
The Whisper model weights are released by OpenAI under the MIT license.

The screenshots with live translations at the top show other people's work. It belongs to its owners and isn't under the
MIT license.
