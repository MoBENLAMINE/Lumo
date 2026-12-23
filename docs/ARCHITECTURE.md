# How Lumo works

Lumo is one Qt 6 process (`lumo`) plus a tiny C relay (`lumo-hook`) that agents run on each hook event.

```
src/
  main.cpp          wiring: every object below, exposed to QML as a context property
  HookServer        Unix socket server for lumo-hook
  AgentHub          sessions, steps, diffs, pending requests; builds the hook's decision
  HookInstaller     merges lumo-hook into ~/.claude/settings.json (diff, backup, explicit Apply)
  Shell             the Wayland layer-shell surface, input region, tray, shortcuts, preferences
  ChatBackend       chat through `claude -p` (subscription), the Notion connector, or Ollama
  PlanUsage         5-hour / weekly usage from Anthropic with the Claude Code login
  CloudSessions     your claude.ai/code sessions, listed every minute with the same login
  Companion         the phone companion's server: signed HTTP + long polls on the LAN, QR pairing, UDP discovery
  PhoneDesk         what a phone may do beyond the agents: clothes, music, sound, timers, notes, sessions, chat
  Dictation         push-to-talk: key → microphone → Parakeet → paste
  Speech            sherpa-onnx offline recognizer (Parakeet TDT 0.6B v3, int8)
  Vocabulary        your words and spoken replacements, applied to transcripts
  EvdevKey          Left Ctrl alone, from /dev/input (hot-plug aware)
  Portal            xdg-desktop-portal GlobalShortcuts (fallback key) and RemoteDesktop (paste)
  ActiveWindow      a KWin script reporting the focused app; brings session windows forward
  Music             MPRIS players
  Sounds            synthesized sound effects
  Sessions          past sessions from Claude Code's own files; starts, resumes and writes to them
  Rules, Git, Stats permission rules, a session's changes and pull request, the recap
  UsageWatch        warns when a plan limit gets close, and when it is back
  Automations       "when this happens, do that": a notice, a sound or a message, never an answer to a request
  RemoteAgents      takes the hook's bytes from other machines, on a loopback port reached through SSH
  Selection         the selected text of the app in front: ask about it, or replace it
  Ocr, Clipboard    text in pictures (Windows' own, or tesseract); the clipboard history
  Presence          is somebody at the computer?
  Updates, Health   new versions from GitHub's releases (checked against their digest); the diagnostic
  Looks             the theme in use, the saved ones and light/dark/system, kept as text; the fonts
  LookPreview       the small island of Settings → Themes, in a QML engine of its own
  Options           the newer preferences, one property map QML reads and writes
qml/
  Island.qml        the island: rest · compact · open · dictation, springs and reactions
  Mascot.qml        the character, drawn with scene-graph items and Animators
  Outfit.qml        its clothes, drawn with Qt Quick Shapes (behind the body, on it and in front of it)
  Clothes.js        the costumes' shapes, each a head and an outfit
  Themes.js         the themes: presets, changes, checks of what a file brings in, contrast (plain JavaScript)
  Ui.qml            what the theme in use means for every other file: colors, sizes, fonts
  ThemesPage.qml    Settings → Themes
  fonts/            the themes' fonts (SIL Open Font License, OFL.txt)
  …                 cards, chat, settings
hook/lumo-hook.c    the relay
```

## The hook

Claude Code runs `lumo-hook <Event>` with the event's JSON on stdin. The relay connects to
`$XDG_RUNTIME_DIR/lumo.sock` (the directory must be private; the server must run as the same user) and sends:

```
{"agent":"","event":"PreToolUse","ppid":123,"pids":[123,120,98],"term":"konsole","len":1834}\n
<len bytes of the original payload>
```

`pids` is the chain of parent processes, used to find the session's terminal or editor window.

`PermissionRequest` waits for an answer (110 s at most; Settings can shorten it), and `Stop` waits only when you asked
Lumo to listen after a session finishes, so that a message from the island goes straight in. The app writes back the exact line Claude Code expects —
`{"hookSpecificOutput":{"hookEventName":"PermissionRequest","decision":{…}}}` — and only after a click. No app, no
answer, or a timeout all mean silence, and Claude Code asks in its terminal as usual. Fire-and-forget events never hold
the agent more than a few milliseconds.

The timeouts on both sides live in `hook/protocol.h`, which the relay and the app both include. The app gives up 5 s
before the hook does, and the hook timeout written into `settings.json` is 10 s longer than the hook's wait. Agents
whose `PermissionRequest` Lumo can't answer (anything but Claude Code) get a *notice*: their hook leaves at
once, and the card stays up for 8 s or until it is dismissed.

## The island

A wlr-layer-shell surface (LayerShellQt) on the overlay layer, anchored to the top edge. The window is tall and
transparent; its **input region** follows the island's shape, so the rest of the screen stays click-through. The shape
morphs with spring animations between four modes:

| Mode | When |
|---|---|
| `rest` | nothing going on (a pill with Lumo) |
| `compact` | an agent works, finished, or needs your next prompt |
| `open` | hovered, pinned, or a request is waiting |
| `dictation` | while you dictate |

Every looping animation is gated on visibility, so the hidden or resting island renders no frames.

## Themes

A theme is a flat list of choices. The presets in `qml/Themes.js` hold a shared part, and colors for dark and for
light. What is saved is a *look*, `{ base, name, shared, dark, light }`: the preset it starts from and only what was
changed. `resolve(look, dark)` gives every choice, and `Ui.qml` turns them into what the other files read.

`Looks` keeps this as text in the settings: `theme/mode` (`system`, `light` or `dark`), `theme/current` and
`theme/mine`. The first time, it makes a look from the older `look/theme`, `look/accent`, `look/customAccent`,
`look/customBackground` and `look/opacity`. A `.lumotheme` file is the same JSON, read up to 64 KB; a code is the same
again behind `LUMO-`, in base64. Both go through `Themes.look()`, which drops unknown names and bad colors and brings
sizes back within bounds.

Settings → Themes works on a draft, and `looks.current` changes only on *Apply*. `tests/test_looks.cpp` checks the
older settings, and that every preset and colorway reads in both versions.

The wardrobe is kept apart from the theme, in `island/head` and `island/outfit`. Until a head is picked,
`island/outfit` stands for both, as it did before.

## Dictation

`EvdevKey` reads keyboards in `/dev/input` (needs the `input` group) and reports Left Ctrl held alone: 200 ms with
nothing else pressed starts recording; any other key, mouse button or wheel cancels (that was a shortcut). Without
access, a GlobalShortcuts portal binding is used instead.

Audio comes from the system's default source (`pactl get-default-source`) at 16 kHz mono through Qt Multimedia, while
the speakers are muted. Parakeet loads on a worker thread when you press the key and leaves memory after 5 idle
minutes. The text goes through `Vocabulary`, then onto the clipboard (`wl-copy`) and into the app in front with
Ctrl+V — Ctrl+Shift+V in terminals — sent through the RemoteDesktop portal one key event at a time.

## Cloud sessions

Cloud sessions run on Anthropic's VMs. They never read `~/.claude/settings.json`, so the hook never fires for them and
they can't reach `lumo.sock`. Instead `CloudSessions` asks `api.anthropic.com/v1/code/sessions` once a minute, with the
login Claude Code keeps and the organization from `~/.claude.json`. That is the endpoint the Claude Code CLI itself uses
to list them; it is not a documented public API, so a change on Anthropic's side turns the list off until Lumo follows.

`AgentHub::setCloudSessions` turns each session into an island card (`cloud:<id>`): running or pending is working,
requires action is waiting for you on claude.ai, idle is waiting for your next prompt, failed is an error. A settled
session stays for as long as an idle local one does. Sounds play only for changes Lumo saw happen. A card that you close
stays closed until its status changes. Approvals still happen on claude.ai.

## Chat

`claude -p --output-format stream-json --include-partial-messages` with no built-in tools and no hooks. Any API key in
the environment is removed so the subscription is always what's used. The Notion chat keeps the claude.ai connectors,
waits for the Notion one, and allows only its read tools unless you switch edits on.

## The phone companion

`src/Companion` serves the Android app (`android/`) when you turn it on. Pairing is a QR code holding
`lumo://pair?n=<host>&h=<ipv4,…>&p=<port>&k=<32-byte secret, base64url>`. Each phone gets a secret of its own: the
code on screen becomes that phone's the first time it is used, and a new code is made for the next one. Forgetting a
phone drops only its secret. Exported settings never carry them. Every request carries
`X-Lumo-Time` (ms) and `X-Lumo-Sig` = hex HMAC-SHA256(secret, `METHOD\nTARGET\nTIME\nBODY`); Lumo refuses a time more
than 5 minutes off (and answers its own time, so a phone with a wrong clock can correct itself) and a signature it
has seen before. The secret never crosses the network.

Bodies are encrypted both ways with ChaCha20-Poly1305 (RFC 8439; Monocypher on the computer, the platform's
cipher on the phone, hence Android 9+). The key is HMAC-SHA256(secret, `lumo-enc-v1`); a box is
`nonce(12) ‖ ciphertext ‖ tag(16)`. A request's box is bound to `METHOD\nTARGET\nTIME` (its associated data) and
the answer's to the request's signature, so neither can be replayed elsewhere. Requests say `X-Lumo-Enc: 1`; one
without it gets `426` (an app from before encryption), and only the `401` that carries Lumo's clock is plain.

The watch app (`android/wear`, same application id and key as the phone app) never talks to Lumo itself:
the phone publishes a small summary as the Data Layer item `/lumo/state` (JSON: mood, headline, waiting
requests with a `guarded` flag) and takes answers as `/lumo/act` messages, which go through the same
`Lumo.act` as the app's buttons. A guarded Allow is refused from the watch. For the rest it sends `/lumo/ask`
`{n, computer, what, body}`, the phone asks `/v1/do/<what>` when `askFor` lets it, and sends back `/lumo/answer`
`{n, answer}`. Lumo's clothes in Kotlin (`Clothes.kt`) come from `qml/Clothes.js`: `node android/tools/clothes.mjs`. `android/common` holds the
Compose-drawn Lumo both apps use.

The app pairs with several computers at once, one long poll each. Away from the local network, run both on a
mesh VPN such as Tailscale and pair over its addresses (the code lists every IPv4 the computer has).

- `GET /v1/state?since=N` answers at once if the state changed since N, else waits up to 25 s: the phone keeps
  one such long poll open, from a foreground service while it's in the background.
- `POST /v1/requests/<id>` with `{"action": "allow" | "always" | "deny" | "terminal" | "keepPlanning" | "answer"}`
  calls the same `AgentHub` methods as the island's buttons, so the same checks apply (answers must be the
  question's own labels).
- `POST /v1/do/<what>` is the rest of the computer (`PhoneDesk`): `wear` (Lumo's clothes), `desk` (what the remote
  shows), `music`, `sound`, `screen`, `power`, `timer`, `note`, `shelf`, `recap`, `folders` and `launch` (only a folder
  where a session already ran), `find`, `read` and `resume` (only a session just found), `unqueue`, `chat`. The machine
  is measured only while a phone has asked for `desk` in the last ten seconds. The state also carries `wear`, `timers`,
  `pullRequests` and `runsOut`; a phone that sees no `wear` knows this Lumo is too old for all this.
- `POST /v1/requests/<id>` also takes `{"action": "allowEdited", "command": …}`, for a request that has a `command`.
- `POST /v1/hello` with `{"device": "<name>"}` names the phone in the computer's list.
- `POST /v1/sessions/<id>/prompt` with `{"text": …}` writes to a session (`AgentHub::tell`) and answers how it went:
  `{"how": "sent" | "queued" | "other"}`; `/v1/sessions/<id>/dismiss` takes its card away.
- `POST /v1/shelf` with `{"text": …}` or `{"name": …, "data": <base64>}` (8 MB at most, about 6 of file) adds to the
  shelf; a file goes to Downloads, under a plain name that never replaces one of yours.
- The state's `look` is Lumo's theme, `{id, dark: {...}, light: {...}}` with its colors, shapes and fonts (from `Themes.js`),
  for the phones and watches that follow the computer's.
- The state's `away` says nobody is at the computer (locked, or idle for a while).
- Risky requests carry `risk`. The patterns are in `src/Risk.h` and, for an older computer, in the app's `Prefs.kt`.
- If its address changed, the phone broadcasts `lumo-discover <id>` on UDP 47801, where `<id>` is a hash of the
  secret; only the Lumo with that secret answers, with its port.
