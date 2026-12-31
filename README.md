<div align="center">

<img src="packaging/io.github.mobenlamine.nilo.svg" width="112" alt="Nilo">

# Nilo

### Your AI coding agents, at a glance.

**A tiny glowing friend at the top of your screen that watches over Claude Code — and calls you the moment it needs you.**

[![CI](https://github.com/MoBENLAMINE/Nilo/actions/workflows/ci.yml/badge.svg)](https://github.com/MoBENLAMINE/Nilo/actions/workflows/ci.yml)
![License: MIT](https://img.shields.io/badge/license-MIT-green)
![KDE Plasma 6 · Wayland](https://img.shields.io/badge/KDE%20Plasma%206-Wayland-1d99f3?logo=kde&logoColor=white)
![C++20 · Qt 6](https://img.shields.io/badge/C%2B%2B20-Qt%206-41cd52?logo=qt&logoColor=white)

<img src="docs/media/greeting.gif" width="640" alt="Nilo says hello: the island opens at the top of the screen in a burst of light, Nilo pops up, smiles and waves">

[What it does](#what-it-does) · [Meet Nilo](#meet-nilo) · [Install](#install) · [Set up](#set-up) · [How it works](#how-it-works)

</div>

---

## Why Nilo

AI agents work in terminals you're not looking at. They finish while you're reading something else, and they stop
and wait for an answer you don't know they're asking for.

Nilo lives in a small island at the top centre of your screen, like a notch that comes alive. It shows what every
agent is doing, opens the moment one needs you, and lets you answer right there: approve a command, pick an answer,
read a plan, watch the diff. Then it gets out of your way.

It's native through and through: C++20 and Qt Quick, no web view. The island animates on the GPU, and it uses
**0 % CPU** while nothing happens.

## What it does

<img src="docs/screenshots/session.png" width="440" align="right" alt="A Claude Code session in the island: what you asked, the answer, the files changed with a diff, and the steps">

### Your agents, live

- **Every Claude Code session**: what it's doing now, what you asked, its answer, the files it changed (click for the
  diff), its tasks and sub-agents, its model, context and cost, and a timeline of its steps. ↗ brings its terminal or
  editor forward.
- **Write back**: answer a session from its card. A working one keeps your message for the end of its turn.
- **Start, find, resume**: a new session in any of your projects, and every past one, searched by what was said.
- **Review the changes** of a session in a window of its own: click a line, leave a note, send them all to Claude.
- **Approvals and questions**: Allow, Deny or Always (Claude Code's own "don't ask again"), or answer in the terminal.
  `AskUserQuestion` prompts, single or multiple choice, several at once, or in your own words. Nilo says what a risky
  command could do, and its button must be held; you can edit the command, or deny with a note.
- **Plans**: read Claude's plan in the island, then Approve, Approve + auto-accept edits, or Keep planning with your
  feedback.
- **Cloud sessions**: your sessions on claude.ai/code, working, needing you, done or failed. ↗ opens one in Claude
  Desktop. A switch in Settings turns the list off.

- **Pull requests**: the branch's PR and its checks on the card (through GitHub's `gh`).
- **Rules, projects, automations**: see and remove Claude Code's permission rules, give each project a color, an outfit
  and a sound, and let Nilo tell you, or write to the session, when something happens. None can allow a request.
- **Recap**: your day or week with Claude, and when your limits run out at this pace.
- **Other machines**: sessions on a server or a virtual machine, through your own SSH connection.

### On your phone

- **Nilo for Android** (in `android/`): your sessions, their diffs and steps, and every request, on your phone.
  Allow, Deny, Always, approve a plan or answer Claude's questions from the app, or right from the notification.
- **Pairing by QR code**: Settings → Claude Code → *Answer from your phone*, then scan. Same Wi-Fi, no account, no
  cloud. Each request is signed with the secret in the code; the phone finds the computer again if its address
  changes.

- **Write to a session**, or reply from the notification of a finished one, or by voice from a watch.
- **The computer in your hand**: choose Nilo's clothes and it changes on the computer at once; start a session or take
  up an old one; music, sound, brightness, timers, notes, recap, lock and sleep.
- **On a watch** (Wear OS): your sessions and requests, the wardrobe, a remote, timers, notes and new sessions by voice,
  a tile, and Claude's plan on the watch face.
- **Share to Nilo**: a text, a link, a photo or a file (6 MB) lands on the computer's shelf.
- **Only when it matters**: notifications only while you are away from the computer, quiet hours, muted projects, the
  work in progress as a Live Update on Android 16, and Allow or Deny on the widget for requests with nothing risky.
- **Away from home**: install Tailscale on both and pair again; each phone has a secret of its own.

### Your voice, anywhere

- **Hold <kbd>Left Ctrl</kbd>, speak, let go**: the words are pasted where you type. Two taps for hands-free,
  <kbd>Esc</kbd> to cancel.
- **Offline**: [Parakeet v3](https://huggingface.co/nvidia/parakeet-tdt-0.6b-v3) in 25 languages through
  [sherpa-onnx](https://github.com/k2-fsa/sherpa-onnx), about 0.1 s per second of speech, on your computer.
- **Thoughtful**: speakers muted while it listens, your clipboard given back, your words always spelled your way,
  spoken shortcuts.
- **Your words, your way**: a dictionary, snippets (say a short phrase, paste a whole text), an optional clean-up by
  Claude on your plan (as said, natural or polished, per app), and statistics: words, time saved, days in a row,
  words a day and where you dictate. Your words show while you speak, voice notes are kept, and a style can translate.

### Claude, one hover away

- **Chat** with Claude on **your Pro or Max plan**, through the Claude Code CLI you're signed in to: no API key. Or
  a local Ollama model. Drop a file on the island to ask about it.
- **Conversations** are kept on your computer if you want, and searchable from the command palette.
- **Any selected text**: ask Claude about it, or say how to change it.
- **Notion**: chat about your Notion through your claude.ai connector, read-only unless you allow edits.
- **Plan usage**: your 5-hour and weekly Claude limits, as two rings in the island.

### A companion, not a notification

- **Nilo** reacts to everything: it works with your agents, calls you, celebrates, sulks, and gets dizzy if you poke
  it too much. Every reaction has its own synthesized sound.
- **It says hello** when it starts, and dances on the beat of whatever you play.
- **Your screen**: the island sits on the screen you pick, and goes back there when you plug it in again.
- **Music**: what's playing in any MPRIS player, with controls.
- **Instinct**: hands chat answers, sessions and dictations to the Instinct assistant through you (an email to Instinct,
  pre-filled; you press Send).

### Your desktop, in the island

Each page works only while it shows, so Nilo stays light.

- **Music**: a bigger player whose cover turns over on a new song, tinted by the album art, with a visualizer that
  swells with the music; a **fullscreen player** with **synced lyrics** (LRCLIB), line by line.
- **Today**: the weather for your city (Open-Meteo, no account, no IP lookup) and a **calendar** with holidays and
  your own events from your calendars' private iCal links.
- **Controls**: Wi-Fi and Bluetooth (with their networks and devices), microphone, keep awake, Do Not Disturb,
  power mode; volume, microphone and brightness; the sound output; a per-app **mixer**; the battery and its health.
- **System**: CPU, GPU, memory and network with sparklines, the busiest programs, your IPs.
- **Tools**: several named timers, stopwatch and focus sessions (counted down in the pill) that hold the rest back, a
  color picker, a screenshot, the text in a picture, notes, a clipboard history (off at first), the
  **shelf** (drop files or text on the island), and lock, sleep, log out, restart and shut down.
- **Pills** for the battery and, if you want, your desktop's notifications; a **resting pill** with a clock and
  the items you pick, or a **long pill**; a **dashboard** that gives a whole screen to these pages.
- **Themes**: twelve to start from, each in a dark and a light version that can follow the system. Colors, shapes,
  navigation, fonts, backdrop and motion can all be changed, or taken from another theme, with a preview before you
  apply. The accent can come from the theme, the desktop, your wallpaper or the album art. Save your own, and share
  one as a file or a code (Settings → Themes).
- **Reduce motion**, and an island hidden while a game or video is fullscreen.
- **Command palette**: everything by name. **Pages** in the order you like, larger text, high contrast, the keyboard
  everywhere, and Nilo standing on the taskbar (Windows).
- **Reminders** before your calendar's events, with a button to join the call.
- **Updates**: Nilo tells you when a version is out, checks the download, and installs it on your click (Windows). A
  diagnostic page says what is missing.
- **Languages**: English, French and Arabic.

<br clear="right">

<table>
<tr>
<td width="50%"><img src="docs/screenshots/plan.png" alt="Approving Claude's plan from the island"></td>
<td width="50%"><img src="docs/screenshots/question.png" alt="Answering Claude's question from the island"></td>
</tr>
<tr>
<td align="center"><sub>Read the plan, approve it or send it back</sub></td>
<td align="center"><sub>Answer Claude's questions without leaving your work</sub></td>
</tr>
</table>

<p align="center"><img src="docs/screenshots/compact.png" width="270" alt="The compact island while an agent works"><br><sub>While an agent works, the island stays small</sub></p>

## Meet Nilo

Nilo is a cousin of Claude's Clawd: a blocky little body in Claude's terracotta, two arms, four stubby legs, and a
glowing screen for a face. The light on that screen tells you how your agents are doing at a glance.

<p align="center"><img src="docs/media/moods.png" width="720" alt="Nilo's moods: idle, working, needs you, done, waiting, sad, dizzy and annoyed"></p>

It has a wardrobe, too, in two halves: what goes on its head and what goes on its body. Wear a whole costume (ninja,
pirate, swordsman, samurai, fighter, a white jellaba) or mix two. Right-click Nilo in the island, or open Settings →
General. **Auto**, for the head, puts the headphones on by themselves while music plays.

<p align="center"><img src="docs/media/outfits.png" width="720" alt="Nilo dressed up: ninja, pirate, swordsman, samurai, fighter, a white jellaba, a crown and a Moroccan tarbouche"></p>

## Install

### Windows 11

Download `Nilo-<version>-setup.exe` from the [releases](https://github.com/MoBENLAMINE/Nilo/releases) and run it: it
installs for you alone, without administrator rights. Until the installer is signed, Windows may warn about an unknown
publisher (*More info → Run anyway*); `SHA256SUMS` in the release lets you check the file. Every CI run also has the
installer (`Nilo-windows-setup`) and a folder that runs as it is (`Nilo-windows-x64`).

### Arch Linux / CachyOS

```bash
git clone https://github.com/MoBENLAMINE/Nilo.git
cd Nilo/packaging/arch && makepkg -si
```

### From source

Needs Qt ≥ 6.5 (Base, Declarative, Multimedia, ShaderTools), LayerShellQt, KF6 GlobalAccel, `wl-clipboard`, `pactl`,
and CMake, plus Qt's Linguist tools (`qt6-tools`) for the translations. The speech engine (sherpa-onnx) is downloaded
on first configure.

```bash
cmake -S . -B build -DCMAKE_INSTALL_PREFIX=$HOME/.local
cmake --build build -j
ctest --test-dir build --output-on-failure
cmake --install build
```

Then start **Nilo** from your app menu.

## Set up

1. **Claude Code**: Settings → Claude Code → *Connect…* shows the exact change to `~/.claude/settings.json`, makes a
   dated backup, and writes only when you click Apply. If Nilo isn't running, its hook exits at once: Claude Code is
   never held up.
2. **Dictation**: Settings → Dictation, download Parakeet (≈640 MB) or reuse an existing copy. Wayland lets no app
   see a lone <kbd>Ctrl</kbd>, so add yourself to the `input` group once and log in again:
   `sudo usermod -aG input $USER`. Without it, Nilo falls back to a desktop shortcut (<kbd>Ctrl+Alt+Space</kbd>).
3. **Chat**: sign in to the `claude` CLI; Nilo uses that login. For Notion, connect Notion at claude.ai → Settings →
   Connectors.

4. **Phone** (optional): install the APK from the latest CI run (`Nilo-android`), then Settings → Claude Code →
   *Answer from your phone* and scan the code with the app. Nilo listens on TCP 47800 (UDP 47801 to be found
   again); on Windows, allow it through the firewall on private networks when asked.

| Shortcut | |
|---|---|
| Hold <kbd>Left Ctrl</kbd> | Dictate (two taps: hands-free) |
| <kbd>Meta+Alt+N</kbd> | Open the chat |
| <kbd>Meta+Alt+I</kbd> | Show or hide the island |
| <kbd>Meta+Alt+Y</kbd> | Allow the top request (approves a plan) |
| <kbd>Meta+Alt+D</kbd> (Windows: <kbd>Win+Alt+X</kbd>) | Deny the top request (sends a plan back) |
| <kbd>Meta+Alt+P</kbd> | The command palette |
| <kbd>Meta+Alt+A</kbd> | Ask Claude about the selected text |
| <kbd>Meta+Alt+E</kbd> | Change the selected text by voice |
| <kbd>Meta+Alt+V</kbd> | Keep a voice note |

On Windows, <kbd>Meta</kbd> is the <kbd>Win</kbd> key.

## Privacy

No telemetry, no account. Nilo talks only to what you use: Anthropic (through the Claude Code CLI, its usage
endpoint, and the list of your cloud sessions, all with your Claude login; the cloud list can be switched off in
Settings → Claude Code), your local Ollama, the Notion connector of your Claude account, and GitHub, once to
download the speech engine and once a day to look for a new version (a switch in Settings → Updates). Speech is recognized on your computer. The phone companion is off until you turn it on; it then speaks
only to phones holding the pairing secret, on your local network, and everything it sends is encrypted
(ChaCha20-Poly1305). Nothing is sent, published or approved without your
click.

## How it works

```
Claude Code ─hook─▶ nilo-hook (C, ~1 ms) ─$XDG_RUNTIME_DIR/nilo.sock─▶ HookServer ─▶ AgentHub ─▶ QML island
                        ▲                                                  │
                        └──────────── decision (Allow / Deny / answers) ◀──┘
```

A few rules hold everywhere:

- **Never block an agent.** No Nilo, no answer, or a timeout all mean silence, and Claude Code asks in its terminal
  as usual.
- **Nothing without your click.** Nilo never approves, sends or publishes on its own.
- **Quiet when idle.** Every looping animation stops while it isn't visible.

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the hook protocol, the Wayland layer-shell island, the
dictation pipeline and more. Want to help? Read [CONTRIBUTING.md](CONTRIBUTING.md).

## Credits

Inspired by [Coucou](https://github.com/Louis-CFM/coucou) by Louis Raillé. Nilo is an independent rewrite: no code,
character, sounds or icons come from Coucou. Nilo is a cousin of Claude's Clawd in spirit, drawn from scratch. Speech
recognition: NVIDIA Parakeet through k2-fsa's sherpa-onnx. QR codes: Project Nayuki's QR Code generator (MIT). Phone
scanner: ZXing Android Embedded (Apache 2.0).

The themes' fonts come with Nilo, under the SIL Open Font License 1.1: Archivo, Bricolage Grotesque, Doto, Figtree,
Hanken Grotesk, Instrument Sans, Inter, Jersey 15, JetBrains Mono, Overpass, Readex Pro, Reem Kufi and Sometype Mono.
Their authors and the license are in [qml/fonts/OFL.txt](qml/fonts/OFL.txt).

## License

[MIT](LICENSE) © 2026 Mohammed Benlamine
