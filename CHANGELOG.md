# Changelog

## Unreleased

### Added
- Settings → Themes: twelve themes, each in a dark and a light version, following the system or fixed on one. Change
  their colors, frame, navigation, cards, backdrop, fonts and motion, or take a part from another theme, on a small
  island that shows the result; Lumo changes when you apply. Undo and redo, a warning when a text is hard to read,
  a palette from one color or a picture, "Surprise me", themes of your own, and sharing by file or code.
- Thirteen font families for the themes, under the SIL Open Font License (`qml/fonts/OFL.txt`).
- Six costumes: ninja, pirate, swordsman, samurai, fighter and a white jellaba. The first five are original drawings;
  a costume chosen in an earlier build moves to the one that takes its place.
- Sessions: write to one from its card (queued until it finishes), start a new one, search and resume the past ones,
  see its tasks, sub-agents, model, context, cost, pull request and checks, and review its changes line by line.
- Requests: what a risky command could do, a button to hold for it, the command to edit, a note with a refusal, what
  "Always" adds, and an answer in your own words to Claude's questions.
- Plan limits announced at 80 and 95 %, a recap of the day or week, permission rules, a look for each project,
  automations, and sessions from other machines over SSH.
- Ask Claude about the selected text, or change it by voice; voice notes; words shown while you speak; a style that
  translates; the text in a picture; kept chat conversations.
- A command palette, several named timers, notes, a clipboard history (off at first), reminders with a button to join
  the call, a notification history, focus sessions that hold the rest back, Lumo on the taskbar (Windows), three outfits
  to earn, pages in your order, larger text, high contrast and the keyboard everywhere.
- Windows installer, updates from inside Lumo, a first-start tour and a diagnostic page.
- Phone and watch: write to a session, reply from a notification or by voice, share to the shelf, notifications only
  while you are away, quiet hours, muted projects, Live Updates (Android 16), answers on the widget, a secret for each
  phone, and quick reconnection when the network changes. Update the phone app and Lumo together.
- Phone: a page for the computer. Choose Lumo's clothes and it changes on the computer at once, start a session, find,
  read and take up old ones, ask Claude, drive the music, the sound and the screen, timers, notes, shelf, recap, lock
  and sleep. Each session shows its tasks, sub-agents, context, cost and pull request; edit a command before you allow
  it, dictate, hear an answer read aloud, keep quick replies, search the history.
- Watch: every session with its tasks and whole last answer, the wardrobe, a remote, timers, notes and new sessions by
  voice, Claude's chat, a tile, and Claude's plan on the watch face.
- Lumo for Android, a phone companion: your sessions (with their diffs and steps), plan usage and every request
  on your phone. Allow, Deny, Always, approve or send back a plan, and answer Claude's questions in the app or
  from the notification, even with the app closed. Pair it with the QR code in Settings → Claude Code → *Answer
  from your phone*; it works on your local network, with every request signed and everything encrypted
  (ChaCha20-Poly1305), and is off until you turn it on. The app follows several computers at once, asks for
  your fingerprint before a risky command (rm -rf, git push, sudo…), renders plans and answers as Markdown,
  keeps a history of your answers and finished sessions, warns when plan usage crosses 80 % and 95 %, has its
  own sounds, a home-screen widget, a Quick Settings tile, a light theme and wallpaper colors, and a two-pane
  layout on tablets. A GitHub release workflow publishes the APK for Obtainium.
  Deny with a note tells Claude why (or what to do instead); the island's own Deny is unchanged. A long press
  on the app icon offers *Scan a code*.
  The app looks like the desktop: Lumo is drawn live with his moods, blinks and glances (tap him), the
  black island glows with his mood, a request swipes right to allow and left to deny, pulling down
  reconnects, sessions filter by state, and pages slide.
- Lumo for Wear OS, shipped with the phone app (Lumo-wear.apk): Lumo on your wrist with his moods, the
  requests waiting on you with Allow and Deny (a fingerprint-guarded Allow stays on the phone), answers to
  Claude's questions, and a watch-face complication with the count. It talks to the computer through the
  phone, over the Wear OS Data Layer: nothing to pair on the watch.
### Changed
- Settings wears the whole theme, not only its colours: its sidebar, its titles, its background and, on Windows 11, its title
  bar (the tour, the dashboard and the review window too).
- The theme, accent and opacity settings moved to Settings → Themes. What you had chosen is kept as a theme.
- The wardrobe has two halves, head and body, that you can mix.
- Settings → Claude Code no longer mentions other companies' agents: the Codex, Gemini and Cursor code is gone.
- Exported settings no longer carry the phone's pairing.
- Instinct: "Send to Instinct" opens an email to Instinct, written in and ready to send. The address is set in Settings → Instinct, and the text is also copied. WhatsApp is no longer needed.

### Fixed
- Windows: launch at login starts the installed Lumo, not an older copy in another folder; Allow moves to Win+Alt+O when
  another app holds Win+Alt+Y (the diagnostic page lists every shortcut that is taken); lumo.exe carries its version; the
  glass theme rests while nothing moves behind the island.
- The diagnostic page's button for Claude Code's hooks opens the change to approve, instead of preparing it out of sight.
- The lamp's light follows the island's round corners, in the pill too, instead of showing a square one behind them.
- The island no longer redraws at the screen's full rate while it is open, while a request waits, or while Lumo dances in
  the small island.
- While Claude works, the small island draws about 4 images a second instead of the screen's full rate, and the first-start
  tour no longer comes back, or keeps Lumo busy, when it is left open behind other windows.
- Lumo could go silent for good: the sound server remembers each app's volume, and Lumo's own sounds could be left at zero or muted (for example from the mixer). Lumo's sounds no longer appear in its own mixer (they have their own volume in Settings → General), and Lumo puts its sound back to full if it ever finds it muted.

- Ideas from Astraeus, written anew for KDE: pages in the island (Music, Today, Controls, System, Tools), a
  fullscreen player with synced lyrics, a calendar, Wi-Fi, Bluetooth and mixer control centers, the shelf, timers,
  battery and notification pills, a configurable resting pill and long pill, themes (light, glass, custom,
  Starfall), an accent from KDE or the wallpaper, reduce motion, a full-screen dashboard, settings export and
  import, and a problem report. Each page works only while it shows.
- Lumo says goodbye when you quit it: the island opens, Lumo waves with "See you soon!", winks, then spins
  away into the light as the island closes, with its own "bye" sound. A click quits at once.
- Music from a player that starts after Lumo (a browser tab, Zen, Firefox…) now shows up and makes Lumo
  dance; before, Lumo only saw players that were already there when it started.
- A new Lumo, a cousin of Claude's Clawd: a blocky body in Claude's terracotta with little arms and four
  stubby legs, a soft aura, and a glowing screen for a face. Each mood changes the light: cyan while working,
  amber when it needs you, arcs when happy, slits when sad, spinning crosses when dizzy. New app icon.
- Eight new outfits replace the old ones: crown, Moroccan tarbouche, lion, engineering student, engineer,
  military dress uniform, headphones and sunglasses. "Auto" puts the headphones on while music plays; a
  saved choice from before (a witch hat…) acts as Auto.
- Lumo says hello when it starts: the island opens in a burst of light, Lumo pops up, smiles and waves
  with its little arm, then the island goes back to what it was. Its own sound follows every step: a rising
  swell, chimes as the light scatters, a "ta-da" when it smiles, a "hi" on each wave, and a falling swell. A request or a dictation comes first; a
  click skips it. Settings → General → "Say hello when Lumo starts" (on by default) also replays it.
- Settings → General → Screen puts the island on the screen of your choice. If that screen is unplugged,
  the primary one takes the island until it's back.
- New expressions, each with its own sound: "> <" when poked (ouch, giggle or poke, never the same twice),
  spinning spirals and "Too many pokes!" in the island when it's dizzy, dozing off with drifting z's after
  ten quiet minutes and a yawn when it wakes, heart eyes and floating hearts when you rest the pointer on it,
  a wink after it celebrates, and a thinking face with three pulsing dots while the chat thinks.
- Dictation, your way: edit your dictionary in Settings; snippets paste a whole text when you say only their
  short phrase; Styles can have Claude clean your words up (Natural or Polished, per app, through the `claude`
  CLI on your plan; As said by default); and Statistics show time saved, days in a row, words a day and the
  apps you dictate in.
- The music card has shuffle, repeat and volume, when the player offers them.
- Lumo dances on the beat: it listens to what your computer plays (in memory, nothing recorded), finds the
  tempo and moves on every beat — a nod, a sway, a side step, a hop, a pumping arm, now and then a twirl —
  changing move every two bars, bigger on the hard beats. Without `parec` or `pw-record` it keeps a steady
  tempo instead.
- Lumo speaks English, French and Arabic: Settings → General → Language (System follows your desktop), switched live.
- Settings can be searched: a field in the sidebar (or Ctrl+F) finds any setting and takes you to it.
- A new README: the launch greeting as an animated hero, Lumo's moods and outfits, and the features grouped
  by what they do for you.
- Sounds work from the start: they follow the system's default output, so a Lumo started at login, before
  the sound server had picked an output, no longer stays silent until you switch outputs.
- The island and Settings match: a depth gradient and a rim lit by the agent's colour on the island, a lit
  stage for Lumo in Settings → About, and one shared palette.

- Cloud sessions: your Claude Code sessions on claude.ai/code appear in the island (working, needs you, done, failed),
  with ↗ to open them in the browser. A switch in Settings → Claude Code turns the list off.
- Allow or deny the top request from anywhere: Meta+Alt+Y allows, Meta+Alt+D denies (a plan is approved, or
  Claude keeps planning). The keys show on the request card and can be changed in System Settings → Shortcuts.

### Fixed
- Connecting to Claude Code no longer rewrites a `settings.json` that isn't valid JSON (which used to drop everything
  but Lumo's hooks); Lumo now asks you to fix the file first. Two applies in the same second each get their own backup.
- Lumo no longer renews your Claude login itself. Renewing rotates the refresh token and could sign Claude Code out;
  plan usage now uses the login only while it is valid, and the status line otherwise.
- Permission notices from agents Lumo can't answer for (Gemini CLI, Cursor…) no longer vanish the moment they appear.
- Updating `lumo-hook` swaps it in atomically, so a hook starting at that moment never finds it missing.
- Muting the speakers for dictation works whatever the desktop's language, and no longer blocks the island.
- Session process chains and old daily word counts no longer pile up.

### Changed
- The hook and the app share their timeouts and limits through `hook/protocol.h`.
- The sherpa-onnx download is checked against a pinned SHA-256.
- Tests can be turned off with `-DLUMO_BUILD_TESTS=OFF`; new installer tests; the music test now runs (and skips
  without a session bus). CI runs every test, adds an ASan + UBSan job and an advisory `qmllint`.

## 0.1.0 — 2026-11-01

First release.

- The island: rest, compact, open and dictation modes on a Wayland layer-shell surface; 0 % CPU when idle.
- Claude Code sessions: live activity, your prompt, the answer, files changed with diffs, a step timeline, and a
  button that brings the session's window forward.
- Allow / Deny / Always, `AskUserQuestion` answers, and plan approval with feedback.
- Hold Left Ctrl to dictate, offline with Parakeet v3; vocabulary and spoken replacements; speakers muted while
  listening.
- Chat on your Claude subscription (Claude Code CLI) or Ollama; Notion chat through your claude.ai connector.
- Claude plan usage from Anthropic; music from any MPRIS player; ten outfits with seasons; Instinct relay.
