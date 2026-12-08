#!/usr/bin/env bash
# Starts the app, drives it over IPC, checks the replies, quits it.
set -u
exe="$1"
fail=0
log="$(wslpath "$(cd /mnt/c && cmd.exe /c 'echo %LOCALAPPDATA%' | tr -d '\r')")/R-TP0/run.log"
send() { "$exe" --send "$@" | tr -d '\r'; }
expect() {  # expect <reply prefix> <command...>
    local want="$1"; shift
    local got; got="$(send "$@")"
    if [[ "$got" == "$want"* ]]; then echo "pass: $* -> $got"; else echo "FAIL: $* -> '$got' (want '$want...')"; fail=1; fi
}

expect "err no running instance" ping

plugin_dir="$(dirname "$exe")/test-plugins"
settings_dir="$(dirname "$exe")/tmp/smoke-settings"  # never the user's own settings
rm -rf "$settings_dir"
start() { "$exe" --plugin-dir "$(wslpath -w "$plugin_dir")" --settings-dir "$(wslpath -w "$settings_dir")" & pid=$!; }
start
for _ in $(seq 50); do [[ "$(send ping)" == "ok pong" ]] && break; sleep 0.1; done

expect "ok pong"                         ping
# Only a client with this run's token gets through (the file is in the user's own AppData).
token_file="$(dirname "$log")/ipc-token"
[[ "$(wc -c < "$token_file")" == 64 ]] && echo "pass: a 64-digit token is written" || { echo "FAIL: token file"; fail=1; }
cp "$token_file" "$token_file.keep" && echo wrong > "$token_file"
expect "err bad token"                   ping
mv "$token_file.keep" "$token_file"
expect "ok pong"                         ping
expect "ok $(sed -nE 's/^project\(r-tp0 VERSION ([0-9.]+) .*/\1/p' "$(dirname "$0")/../CMakeLists.txt")" version
expect "ok visible=1 topmost=1"          state
for _ in $(seq 20); do [[ "$(send plugins)" != "err still starting" ]] && break; sleep 0.1; done
plugins="$(send plugins)"
for want in "echo-engine engine 1.0" "echo-output output 1.0" \
            "bad-magic.dll REJECTED not an R-TP0 plugin (wrong magic)" \
            "bad-abi.dll REJECTED built for plugin ABI 6, this app needs 5" \
            'bad-compiler.dll REJECTED built with compiler "some other compiler"' \
            "no-export.dll REJECTED not an R-TP0 plugin (no rty_plugin_info export)" \
            "not-a-dll.dll REJECTED can't load it"; do
    [[ "$plugins" == *"$want"* ]] && echo "pass: plugins lists: $want" || { echo "FAIL: plugins lacks: $want"; fail=1; }
done
expect "ok tab=input"                    debug-tab   # opens on the user's settings, not the log
expect "ok results=1 flags=2 language=en text=echo 16000 samples" plugin-test echo-engine
expect "err no loaded engine plugin named bad-magic" plugin-test bad-magic
# Loopback capture of the default output: about a second of samples, silent or not, through the echo engine.
expect "ok recording"                    capture start
sleep 1
got="$(send capture take echo-engine)"
[[ "$got" =~ seconds=(0\.[89]|1\.[0-9]).*text=echo\ 1[0-9]{4}\ samples ]] && echo "pass: capture ~1 s: $got" || { echo "FAIL: capture: $got"; fail=1; }
expect "ok stopped"                      capture stop
expect "ok recording"                    capture start
sleep 1
expect "ok seconds=1"                    capture save "$(wslpath -w "$(dirname "$exe")/tmp/smoke-capture.wav")"
expect "ok stopped"                      capture stop
expect "err usage: capture"              capture sideways
# Input page: pick a source and switch listening on and off, as the user does.
expect "ok |"                            devices
expect "ok source=Default output"        plugin-setting input source
expect "ok engine=echo-engine"           plugin-setting input engine
expect "ok listen=false"                 plugin-setting input listen
if compgen -G "$(dirname "$exe")/../models/*.bin" >/dev/null; then  # listening needs a model file
    expect "ok listen=true"                  plugin-setting input listen true
    sleep 0.5
    expect "ok running=1"                    live state
    expect "ok"                              live heard
    expect "ok listen=false"                 plugin-setting input listen false
    sleep 0.5
    expect "ok running=0"                    live state
else
    echo "skip: listening (no model in models/)"
fi
# A device that goes away (unplugged, disabled): listening waits and carries on by itself when it's back.
expect "ok running=1 waiting=0"          live start echo-engine
expect "ok running=1"                    live lose
sleep 1.5
expect "ok running=1 waiting=0"          live state
grep -q 'the default output is gone: waiting for it' "$log" && grep -q 'the default output is back: listening again' "$log" &&
    echo "pass: a lost device is waited for and reconnected" || { echo "FAIL: no reconnect in run.log"; fail=1; }
expect "ok running=0"                    live stop
# Outputs: the subtitle is on by default, plugins are off; results go to every running output.
expect "ok on-screen built-in running | echo-output 1.0 off" outputs
expect "ok"                              result final hello from the app
[[ "$(send state)" == *"text=hello from the app" ]] && echo "pass: a result reaches the subtitle" || { echo "FAIL: result on screen"; fail=1; }
expect "ok echo-output running"          output echo-output on
expect "ok"                              result final hello from the app
expect "ok"                              result partial and more
[[ "$(send state)" == *"text=hello from the app hello from the app and more" ]] && echo "pass: partial follows final" || { echo "FAIL: partial on screen: $(send state)"; fail=1; }
expect "ok"                              result clear+final+paragraph fresh
[[ "$(send state)" == *"text=fresh" ]] && echo "pass: clear" || { echo "FAIL: clear: $(send state)"; fail=1; }
expect "err usage: result"               result loud nope
expect "ok on-screen off"                output on-screen off
expect "ok visible=0"                    state
expect "ok on-screen running"            output on-screen on
expect "ok visible=1"                    state
expect "err no output named nope"        output nope on
expect "err usage: output <name> on|off" output on-screen maybe
expect "ok tab=outputs"                  debug-tab outputs
expect "ok debug=visible"                debug show
expect "ok"                              theme dark
expect "ok"                              screenshot debug "$(wslpath -w "$(dirname "$exe")/tmp/smoke-outputs-dark.png")"
expect "ok"                              theme system
expect "ok debug=hidden"                 debug hide
expect "ok tab=log"                      debug-tab log
expect "ok"                              text "héllo wörld, 你好"
expect "ok"                              state   # prints the rect for the log
[[ "$(send state)" == *"text=héllo wörld, 你好" ]] && echo "pass: UTF-8 text round-trips" || { echo "FAIL: text round-trip"; fail=1; }
h1=$(send state | sed -E 's/.*rect=[0-9-]+,[0-9-]+,[0-9]+,([0-9]+).*/\1/')
expect "ok font_size=28"                 get font_size
expect "ok font_size=40"                 set font_size 40
expect "err font_size must be 8-144"     set font_size 999
expect "err font_size must be 8-144"     set font_size 12abc
expect "err unknown setting: colour"     get colour
expect "ok font=Consolas"                set font Consolas
expect "ok line_spacing=150"             set line_spacing 150
expect "ok paragraph_spacing=30"         set paragraph_spacing 30
h2=$(send state | sed -E 's/.*rect=[0-9-]+,[0-9-]+,[0-9]+,([0-9]+).*/\1/')
(( h2 > h1 )) && echo "pass: bigger font grows the box ($h1 -> $h2 px)" || { echo "FAIL: box height $h1 -> $h2"; fail=1; }
expect "ok"                              text "first paragraph\nsecond paragraph"
h3=$(send state | sed -E 's/.*rect=[0-9-]+,[0-9-]+,[0-9]+,([0-9]+).*/\1/')
(( h3 > h2 )) && echo "pass: a second paragraph grows the box ($h2 -> $h3 px)" || { echo "FAIL: box height $h2 -> $h3"; fail=1; }
expect "ok debug=visible"                debug
expect "ok tab=log"                      debug-tab
expect "ok tab=settings"                 debug-tab settings
expect "err unknown tab: foo"            debug-tab foo
expect "ok font_size=40"                 debug-control font_size     # IPC `set` reached the Settings page
expect "ok font=Consolas"                debug-control font
expect "ok font_size=32"                 debug-control font_size 32  # typing into the Settings page...
expect "ok font_size=32"                 get font_size               # ...changes the style
expect "ok font=Arial"                   debug-control font Arial
expect "ok font=Arial"                   get font
expect "ok font_size=999"                debug-control font_size 999 # out of range: control shows it...
expect "ok font_size=32"                 get font_size               # ...style keeps the last valid value
expect "err unknown control: colour"     debug-control colour
expect "ok text_color=#FFFFFFFF"         get text_color
expect "ok background_color=#000000C8"   get background_color
expect "ok text_color=#FFD700FF"         set text_color "#ffd700"
expect "err text_color must be #RRGGBB or #RRGGBBAA" set text_color gold
expect "ok text_color=#FFD700FF"         debug-control text_color             # IPC `set` reached the swatch
expect "ok background_color=#10203080"   debug-control background_color "#10203080" # as if picked in the dialog...
expect "ok background_color=#10203080"   get background_color                  # ...changes the style
expect "err can't set control background_color to blue" debug-control background_color blue
expect "ok"                              debug-log-has "background_color = #10203080"
expect "err no picker open"              picker state
expect "ok picker=text_color"            picker open text_color
expect "ok mode=hsv color=#FFD700FF"     picker state
expect "ok mode=hsv color=#FF0000FF h=0 s=100 v=100 a=100" picker type hex "#FF0000"
expect "ok mode=hsv color=#800000FF h=0 s=100 v=50" picker type v 50
expect "ok mode=hsl"                     picker mode hsl
expect "ok mode=hsl color=#800000FF h=0 s=100 l=25" picker state
expect "ok mode=hsl color=#000000FF h=0 s=100 l=0"  picker type l 0    # black, but HSL keeps its saturation...
expect "ok mode=hsl color=#FF0000FF h=0 s=100 l=50" picker type l 50   # ...so red comes back
expect "ok mode=rgb"                     picker mode rgb
expect "ok mode=rgb color=#FFFF00FF r=255 g=255 b=0" picker type g 255
expect "ok mode=rgb color=#FFFF0080 r=255 g=255 b=0 a=50" picker type a 50
expect "ok text_color=#FFFF0080"         get text_color        # live preview while the picker is open
expect "ok mode=rgb color=#FFFFFF80"     picker click 150 170  # centre of the circle: no saturation
expect "ok mode=rgb color=#FF000080"     picker click 270 170  # right edge: hue 0, full saturation
expect "ok mode=rgb color=#FF000080"     picker type hex nope  # not a color yet: ignored
expect "err usage: picker type"          picker type h 10      # no H box in RGB mode
rm -f "$(dirname "$exe")/tmp/smoke-picker.png"
expect "ok"                              screenshot picker "$(wslpath -w "$(dirname "$exe")/tmp/smoke-picker.png")"
expect "ok text_color=#FFD700FF"         picker cancel         # back to where it started
expect "ok text_color=#FFD700FF"         get text_color
expect "err no picker open"              picker state
expect "ok picker=background_color"      picker open background_color
expect "ok mode=hsv color=#00FF0040"     picker type hex "#00ff0040"
expect "ok background_color=#00FF0040"   picker ok
expect "ok background_color=#00FF0040"   get background_color
expect "ok"                              debug-log-has "background_color = #00FF0040"
expect "ok"                              debug-log-has "[DebugWindow][App]"
shot="$(dirname "$exe")/tmp/smoke-debug.png"; mkdir -p "$(dirname "$shot")"; rm -f "$shot"
expect "ok"                              screenshot debug "$(wslpath -w "$shot")"
[[ "$(head -c 8 "$shot" | od -An -tx1 | tr -d ' ')" == 89504e470d0a1a0a ]] && echo "pass: screenshot is a PNG" || { echo "FAIL: screenshot is not a PNG"; fail=1; }
want_theme=$([[ "$(cd /mnt/c && reg.exe query 'HKCU\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize' /v AppsUseLightTheme | tr -d '\r')" == *0x0* ]] && echo dark || echo light)
expect "ok theme=$want_theme mode=system" theme                        # follows the Windows app mode
expect "ok theme=light mode=light"       theme light
expect "ok theme=dark mode=dark"         theme dark
expect "err usage: theme [system|dark|light]" theme purple
expect "ok theme=$want_theme mode=system" theme system
# The echo output plugin's registered settings page: a tab drawn by the app, values checked before the plugin sees them.
expect "ok tab=echo output"              debug-tab "Echo output"
expect "ok repeat=1"                     plugin-setting echo-output repeat
expect "ok repeat=3"                     plugin-setting echo-output repeat 3
expect "err repeat must be a whole number from 1 to 5" plugin-setting echo-output repeat 9
expect "ok repeat=3"                     plugin-setting echo-output repeat
expect "ok prefix=hi there"              plugin-setting echo-output prefix hi there
expect "ok loud=true"                    plugin-setting echo-output loud true
expect "err loud must be true or false"  plugin-setting echo-output loud yes
expect "ok mood=grumpy"                  plugin-setting echo-output mood grumpy
expect "err mood must be one of: calm happy grumpy" plugin-setting echo-output mood sad
expect "ok tint=#FF8000C0"               plugin-setting echo-output tint "#ff8000c0"
expect "err no field nope"               plugin-setting echo-output nope 1
expect "err no settings page for plugin echo-engine" plugin-setting echo-engine x
expect "ok"                              debug-log-has "[echo-output][DebugWindow][App]"
expect "ok"                              debug-log-has "setting repeat = 3"
expect "ok"                              result final hello from the app
expect "ok"                              debug-log-has "hi there: got"
expect "ok echo-output off"              output echo-output off
expect "ok"                              theme dark
expect "ok"                              screenshot debug "$(wslpath -w "$(dirname "$exe")/tmp/smoke-plugin-page-dark.png")"
expect "ok"                              theme light
expect "ok"                              screenshot debug "$(wslpath -w "$(dirname "$exe")/tmp/smoke-plugin-page-light.png")"
expect "ok"                              theme system
expect "ok tab=log"                      debug-tab log
expect "ok debug=hidden"                 debug hide
expect "err the debug window is hidden"  screenshot debug "$(wslpath -w "$shot")"
expect "err unknown command: bogus"      bogus
expect "ok log-level=info"               log-level
expect "ok log-level=debug"              log-level debug
expect "ok"                              debug-log-has "[Ipc][App]"
expect "err not in the Log page: zzz"    debug-log-has zzz
expect "err unknown log level: loud"     log-level loud
expect "ok log-level=debug"              log-level
expect "ok verbosity=3"                  verbosity
expect "ok verbosity=2"                  verbosity 2
expect "err verbosity must be 0-3"       verbosity 9
expect "ok verbosity=3"                  verbosity 3
"$exe" ; [[ $? == 3 ]] && echo "pass: second instance exits 3" || { echo "FAIL: second instance"; fail=1; }
check_log() {  # check_log <description> <grep -E pattern>
    grep -qE "$2" "$log" && echo "pass: run.log $1" || { echo "FAIL: run.log $1 (pattern: $2)"; fail=1; }
}
check_log "kept by the second instance"  'info  \[App\] main\.cpp:[0-9]+  started'
check_log "has nested tags"              'debug \[Ipc\]\[App\] ipc\.cpp:[0-9]+  log-level  ->  ok log-level=debug'
check_log "honours verbosity 2"          '^[0-9:.]+ debug \[Ipc\]\[App\] verbosity 2  ->  ok verbosity=2'
# Shortcuts: global hotkeys on their own page, run over IPC as if pressed.
expect "ok debug=Ctrl+Alt+U"             plugin-setting shortcuts debug
expect "ok debug=Ctrl+Alt+F11"           plugin-setting shortcuts debug alt+ctrl+f11
expect "err debug needs Ctrl, Alt or Win" plugin-setting shortcuts debug U
expect "ok clear="                       plugin-setting shortcuts clear ""
expect "ok debug=visible"                debug show
expect "ok tab=shortcuts"                debug-tab shortcuts
expect "ok"                              screenshot debug "$(wslpath -w "$(dirname "$exe")/tmp/smoke-shortcuts.png")"
expect "ok debug=hidden"                 debug hide
expect "ok subtitle"                     shortcut subtitle
expect "ok on-screen built-in off"       outputs
expect "ok subtitle"                     shortcut subtitle
expect "ok on-screen built-in running"   outputs
expect "ok clear"                        shortcut clear
expect "err no shortcut nope"            shortcut nope
# Technical settings wait behind each page's "Show advanced settings".
expect "ok advanced=off"                 advanced listening
expect "ok advanced=on"                  advanced listening on
expect "ok advanced=off"                 advanced listening off
expect "err input has no advanced settings" advanced input
expect "ok debug=visible"                debug show
expect "ok tab=about"                    debug-tab about
expect "ok"                              screenshot debug "$(wslpath -w "$(dirname "$exe")/tmp/smoke-about.png")"
expect "ok tab=listening"                debug-tab listening
expect "ok"                              screenshot debug "$(wslpath -w "$(dirname "$exe")/tmp/smoke-listening-basic.png")"
expect "ok advanced=on"                  advanced listening on
expect "ok"                              screenshot debug "$(wslpath -w "$(dirname "$exe")/tmp/smoke-listening-advanced.png")"
expect "ok advanced=on"                  advanced listening bottom
expect "ok"                              screenshot debug "$(wslpath -w "$(dirname "$exe")/tmp/smoke-listening-bottom.png")"
expect "ok advanced=off"                 advanced listening off
expect "ok debug=hidden"                 debug hide
# Moving the subtitle: only in edit mode (debug window up); its place is kept.
expect "ok debug=hidden"                 debug hide
read -r sx sy sw <<<"$(send subtitle | sed -E 's/.*x=(-?[0-9]+) y=(-?[0-9]+) width=([0-9]+).*/\1 \2 \3/')"
expect "ok none"                         subtitle hit $((sx + sw / 2)) $((sy + 10))   # locked
expect "ok debug=visible"                debug show
expect "ok move"                         subtitle hit $((sx + sw / 2)) $((sy + 10))
expect "ok left"                         subtitle hit $((sx + 2)) $((sy + 10))
expect "ok right"                        subtitle hit $((sx + sw - 2)) $((sy + 10))
expect "err width under 200"             subtitle place 100 100 50
expect "ok x=120 y=140 width=640"        subtitle place 120 140 640
expect "ok debug=hidden"                 debug hide
# Settings to find again after a restart.
expect "ok font_size=33"                 set font_size 33
expect "ok repeat=4"                     plugin-setting echo-output repeat 4
expect "ok post_ms=700"                  plugin-setting listening post_ms 700
expect "ok echo-output running"          output echo-output on
expect "ok visible=1 topmost=1"          state
expect "ok"                              key esc                   # first Esc only asks...
[[ "$(send state)" == *"exit_prompt=1 text="* ]] && echo "pass: first Esc shows the exit prompt" || { echo "FAIL: no exit prompt"; fail=1; }
expect "ok pong"                         ping                      # ...and the app keeps running
sleep 3.5
[[ "$(send state)" == *"exit_prompt=0 text="* ]] && echo "pass: the prompt times out" || { echo "FAIL: prompt didn't time out"; fail=1; }
expect "ok"                              key esc
expect "ok"                              key esc                   # second Esc within 3 s exits
wait "$pid"; code=$?
[[ $code == 0 ]] && echo "pass: Esc Esc exits cleanly" || { echo "FAIL: app exit code $code"; fail=1; }
expect "err no running instance"         ping

check_log "records the confirmed exit"   'exit confirmed with Esc'
check_log "has the engine plugin's lines" '\[echo-engine\]\[Plugins\]\[App\] echo_engine\.cpp:[0-9]+  created'
check_log "has the output plugin's child logger" '\[Sender\]\[echo-output\]\[Plugins\]\[App\] echo_output\.cpp:[0-9]+  echo: got "hello from the app" flags=2'
check_log "gave the plugin its defaults at start" 'on_change repeat = 1'
[[ $(grep -c 'hi there: got "hello from the app"' "$log") == 3 ]] && echo "pass: run.log repeat=3 gave 3 lines" || { echo "FAIL: repeat=3 lines"; fail=1; }
check_log "lists rejections"             'rejected .*bad-magic\.dll: not an R-TP0 plugin'
# Settings are kept across runs, in settings.ini and each plugin's own folder.
ini="$settings_dir/settings.ini"
grep -q '^font_size=33' "$ini" && grep -q '^echo-output=true' "$ini" && echo "pass: settings.ini written" || { echo "FAIL: settings.ini:"; cat "$ini"; fail=1; }
grep -q '^repeat=4' "$settings_dir/plugins/echo-output/settings.ini" && echo "pass: plugin settings in its folder" || { echo "FAIL: plugin settings.ini"; fail=1; }
sed -i 's/^min_speech_ms=.*/min_speech_ms=lots/' "$ini"  # a bad saved value falls back to the default
start
for _ in $(seq 50); do [[ "$(send ping)" == "ok pong" ]] && break; sleep 0.1; done
for _ in $(seq 50); do [[ "$(send plugins)" != "err still starting" ]] && break; sleep 0.1; done
expect "ok font_size=33"                 get font_size
expect "ok x=120 y=140 width=640"        subtitle
expect "ok debug=Ctrl+Alt+F11"           plugin-setting shortcuts debug
expect "ok repeat=4"                     plugin-setting echo-output repeat
expect "ok post_ms=700"                  plugin-setting listening post_ms
expect "ok min_speech_ms=300"            plugin-setting listening min_speech_ms
expect "ok listen=false"                 plugin-setting input listen   # never kept
[[ "$(send outputs)" == *"echo-output 1.0 running"* ]] && echo "pass: output stays on" || { echo "FAIL: outputs: $(send outputs)"; fail=1; }
check_log "warns of the bad saved value" 'saved listening\.min_speech_ms "lots" ignored'
expect "ok"                              quit
wait "$pid"
exit $fail

