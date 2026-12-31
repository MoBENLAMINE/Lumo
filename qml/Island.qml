import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQuick.Window
import "Themes.js" as Themes

// The island: a black notch-like shape at the top of the screen.
//   rest    — nothing going on: the island at its usual size, Nilo dozing; always there
//   hidden  — only when you hid it (the eye button): retracted into the screen
//             edge; a thin strip at the top still wakes it
//   compact — a pill with Nilo and what the agents are doing
//   open    — sessions, approvals, questions and chat
Window {
    id: win
    contentItem.LayoutMirroring.enabled: Ui.rtl
    contentItem.LayoutMirroring.childrenInherit: true
    width: 760
    // Room for a tall island: it may grow to nearly the screen's height.
    height: Math.max(680, Math.min(Screen.height - 20, 1100))
    readonly property real maxOpenH: Math.max(Ui.maxOpenHeight, height - 40)
    visible: false
    color: "transparent"
    title: "Nilo"

    // A running timer, stopwatch or focus session, counting in the pill;
    // a click opens the Tools page.
    component TimerBubble: Rectangle {
        visible: timers.anyRunning
        anchors.verticalCenter: parent ? parent.verticalCenter : undefined
        width: bubbleRow.implicitWidth + 14
        height: 22
        radius: Ui.rc(22)
        color: timers.bubbleKind === "focus" && timers.onBreak ? Qt.rgba(Ui.good.r, Ui.good.g, Ui.good.b, 0.2)
                                                                : Qt.rgba(Ui.accent.r, Ui.accent.g, Ui.accent.b, 0.2)
        Row {
            id: bubbleRow
            anchors.centerIn: parent
            spacing: 4
            Icon {
                anchors.verticalCenter: parent.verticalCenter
                path: timers.bubbleKind === "focus" ? Ui.icons.focus : timers.bubbleKind === "stopwatch" ? Ui.icons.stopwatch : Ui.icons.timer
                size: 12; tint: Ui.text
            }
            Text { anchors.verticalCenter: parent.verticalCenter; text: timers.bubbleText; color: Ui.text; font.pixelSize: Ui.small }
        }
        TapHandler { onTapped: win.openIsland("tools", true) }
    }

    // ------------------------------------------------------------ state
    property bool peek: false
    property bool hoverOpen: false
    property bool pinned: false
    property string tab: "agents"

    readonly property bool hasRequests: hub.requests.count > 0
    // What the island shows: the agents' mood, or a preview from Settings.
    property string previewMood: ""
    readonly property string mood: previewMood || hub.mood
    // A session stopped and waits for your next prompt: show it for a while.
    property bool callingYou: false
    readonly property bool activeMood: win.mood === "working" || win.mood === "alert" || win.mood === "happy" || win.mood === "sad"
    readonly property bool dictating: dictation.state !== "idle"
    readonly property bool resting: shell.alwaysShow
    readonly property bool musicShown: shell.showMusic && music.available && (music.playing || hub.sessions.count === 0)
    readonly property bool dancing: shell.dance && shell.showMusic && music.playing
    // Listen to the music only while Nilo dances to it or the visualizer shows.
    readonly property bool visualizing: prefs.visualizer && music.playing && ((win.mode === "open" && win.tab === "media") || fullscreenPlayer.visible || (dashboard.visible && prefs.dashboardTiles.indexOf("media") >= 0))
    Binding { target: beat; property: "active"; value: (win.dancing || win.visualizing) && win.visible }
    // The theme (Settings → Themes), in its dark or light version.
    readonly property var wornLook: Themes.look(parsed(looks.current))
    function parsed(json) { try { return JSON.parse(json || "{}") } catch (e) { return {} } }
    Binding { target: Ui; property: "look"; value: Themes.resolve(win.wornLook, looks.dark) }
    // Its accent: the theme's own, Claude's, Windows' or KDE's, the wallpaper's,
    // yours, or the album's while music plays.
    readonly property color steadyAccent: Ui.look.accentSource === "custom" ? Ui.look.customAccent
                                        : Ui.look.accentSource === "claude" ? "#D97757"
                                        : Ui.look.accentSource === "kde" ? prefs.desktopAccent
                                        : Ui.look.accentSource === "wallpaper" ? prefs.wallpaperAccent : Ui.look.accent
    Binding {
        target: Ui; property: "accent"
        value: Ui.look.accentSource === "album" && music.playing && music.hasColor ? music.color : win.steadyAccent
    }
    // The phone can wear the same theme.
    Binding {
        target: companion; property: "look"
        value: {
            const accent = Ui.hex(win.steadyAccent)
            const side = dark => {
                const s = Themes.resolve(win.wornLook, dark), o = {}
                for (const k of ["bg", "bg2", "card", "control", "line", "text", "dim", "faint", "accent", "good", "warn", "bad", "info", "shell", "tones",
                                 "radius", "buttons", "outline", "frame", "nav", "toned", "pattern", "font", "headFont", "mono"]) o[k] = s[k]
                if (s.accentSource !== "theme" && s.accentSource !== "album") o.accent = accent
                return o
            }
            return JSON.stringify({ id: win.wornLook.base, dark: side(true), light: side(false) })
        }
    }
    Binding { target: Ui; property: "reduceMotion"; value: prefs.reduceMotion || Ui.look.motion === "still" }
    // Nilo's icon wears Nilo's color (but not each album's: that would redraw it every song)
    Binding { target: shell; property: "accent"; value: Ui.look.niloColor || win.steadyAccent }
    // every text wears the theme's font
    readonly property string wornFont: Ui.look.font
    onWornFontChanged: looks.useFont(wornFont)
    // glass: the desktop shows through the island, blurred by KWin (or DWM);
    // on Windows the island draws liquid glass itself instead
    Binding { target: shell; property: "blur"; value: Ui.seeThrough && !liquidGlass.running }
    Binding { target: Ui; property: "liquid"; value: liquidGlass.running }

    // ------------------------------------------------------------ notices
    // A short pill for what happens around you: the battery, a timer, a
    // desktop notification, a copied color. It steps aside for agents.
    property var notice: null      // { icon, title, text, tint, act }
    // `act`: what a click does. While you focus, nothing but `always` shows:
    // the rest waits in the notification history.
    property int heldBack: 0
    function showNotice(icon, title, text, tint, ms, act, always) {
        if (options.focusMode && !always) { heldBack += 1; return }
        noticeAct = act || null
        notice = { icon: icon, title: title, text: text || "", tint: tint || Ui.accent }
        noticeTimer.interval = ms || 4500
        noticeTimer.restart()
    }
    Timer { id: noticeTimer; onTriggered: win.notice = null }
    property var noticeAct: null

    // ---- what your agents, your plan and your calendar have to say
    Connections {
        target: hub
        function onSettled(sessionId, how) {
            if (!options.doneNotices || how !== "finished" || win.mode === "open") return
            const s = hub.sessions.row(hub.sessions.indexOf(sessionId))
            win.showNotice(Ui.icons.check, s.project || s.agentName || "Claude", (s.lastMessage || qsTr("Finished")).replace(/[*_`#>\[\]]/g, "").replace(/\s+/g, " ").slice(0, 160), Ui.good, 6000,
                           () => win.openIsland("agents", true))
        }
    }
    Connections {
        target: usageWatch
        function onClose(fiveHour, level) {
            win.showNotice(Ui.icons.gauge, fiveHour ? qsTr("5-hour limit at %1%").arg(level) : qsTr("Weekly limit at %1%").arg(level), "", level >= 95 ? Ui.bad : Ui.warn, 7000, null, true)
        }
        function onBack(fiveHour) { win.showNotice(Ui.icons.gauge, qsTr("Your limit is back"), fiveHour ? qsTr("5 hours") : qsTr("The week"), Ui.good, 6000) }
    }
    Connections {
        target: git
        function onChecksDone(title, passed, url) {
            win.showNotice(passed ? Ui.icons.check : Ui.icons.warning, passed ? qsTr("Checks passed") : qsTr("Checks failed"), title, passed ? Ui.good : Ui.bad, 8000, () => Qt.openUrlExternally(url))
        }
    }
    Connections {
        target: calendar
        function onReminder(title, time, minutes, link) {
            sounds.play("needs")
            win.showNotice(Ui.icons.today, title, (minutes > 0 ? qsTr("in %1 min").arg(minutes) : qsTr("now")) + (link ? "  ·  " + qsTr("click to join") : ""), Ui.info, 20000,
                           link ? () => Qt.openUrlExternally(link) : () => win.openIsland("today", true), true)
        }
    }
    Connections { target: agentSessions; function onNotice(text, ok) { win.showNotice(ok ? Ui.icons.check : Ui.icons.warning, text, "", ok ? Ui.good : Ui.warn, 5000, null, true) } }
    Connections { target: automations; function onNotice(title, text) { win.showNotice(Ui.icons.spark, title, text, Ui.accent, 6000) } }
    Connections {
        target: ocr
        function onDone(text, error) {
            if (error.length) { win.showNotice(Ui.icons.warning, error, "", Ui.warn, 6000, null, true); return }
            if (!text.length) return
            shell.copyText(text)
            win.showNotice(Ui.icons.scan, qsTr("Text copied"), text.replace(/\s+/g, " ").slice(0, 120), Ui.good, 5000, null, true)
        }
    }
    Connections {
        target: companion
        function onShared(text, file) { win.showNotice(Ui.icons.shelf, qsTr("From your phone"), text || file.split(/[\/\\]/).pop(), Ui.info, 6000, () => win.openIsland("tools", true)) }
    }
    Connections {
        target: updates
        function onChanged() {
            if (!updates.version.length || win.saidVersion === updates.version) return
            win.saidVersion = updates.version
            win.showNotice(Ui.icons.down, qsTr("Nilo %1 is out").arg(updates.version), qsTr("click to see it"), Ui.accent, 9000, () => { settings.page = 8; shell.settingsRequested() })
        }
    }
    property string saidVersion: ""
    // Focusing is over: say how much waited.
    Connections {
        target: options
        function onChanged(key) {
            if (key !== "focusMode" || options.focusMode || !win.heldBack) return
            const n = win.heldBack
            win.heldBack = 0
            win.showNotice(Ui.icons.bell, n === 1 ? qsTr("1 thing waited while you focused") : n === 2 ? qsTr("2 things waited while you focused") : qsTr("%n things waited while you focused", "", n), "", Ui.info, 6000, () => win.openIsland("today", true))
        }
    }
    // A rest between two rounds isn't focusing.
    readonly property bool focusing: timers.focusRunning && !timers.onBreak
    onFocusingChanged: options.focusMode = focusing
    Connections { target: selection; function onAsked(text) { win.askAbout(qsTr("Selection"), text, "") } }
    Connections { target: shell; function onPaletteRequested() { win.mode === "open" && win.tab === "palette" ? win.closeIsland() : win.openIsland("palette", true) } }

    // Puts a text in the chat as an attachment, ready for your question.
    function askAbout(name, text, question) {
        if (text.length) chat.attachText(name, text)
        openIsland("chat", true)
        chatPane.input.text = question
    }
    function askAboutSession(sessionId) {
        const s = hub.sessions.row(hub.sessions.indexOf(sessionId))
        const file = hub.sessionTranscript(sessionId)
        askAbout(s.project || qsTr("Session"), (file ? agentSessions.conversation(file) : "") || s.lastMessage || "", "")
    }
    // The first thing a new Nilo shows (Settings opens it again).
    Welcome { id: welcome; onConnectRequested: { settings.showReview(); shell.settingsRequested() } }
    Timer { interval: 4000; running: !options.welcomed; onTriggered: welcome.open() }
    ReviewWindow { id: reviewWindow }
    Roamer { id: roamer; mood: win.mood; head: win.head; outfit: win.outfit; onOpened: win.openIsland(win.autoTab(), true) }
    Connections {
        target: power
        function onPlugged(percent) { win.showNotice(Ui.icons.bolt, qsTr("Charging"), percent + "%", Ui.good); sounds.play("plug") }
        function onUnplugged(percent, minutesLeft) {
            sounds.play("unplug")
            win.showNotice(Ui.icons.battery, qsTr("On battery"), percent + "%" + (minutesLeft > 0 ? "  ·  " + qsTr("%1 left").arg(Math.floor(minutesLeft / 60) + ":" + String(minutesLeft % 60).padStart(2, "0")) : ""), Ui.dim)
        }
        function onLow(percent) { win.showNotice(Ui.icons.battery, qsTr("Battery low"), percent + "%", Ui.bad, 8000, null, true); sounds.play("needs") }
    }
    Connections {
        target: notifications
        function onNotified(app, summary, body) {
            if (win.dictating || win.hasRequests) return
            win.showNotice(Ui.icons.bell, summary || app, body.replace(/<[^>]*>/g, "").replace(/\s+/g, " "), Ui.info, 5000)
        }
    }
    Connections {
        target: tools
        function onNotice(text) { win.showNotice(Ui.icons.check, text, "", Ui.good, 2600) }
    }
    readonly property Timers timerObject: timers
    Timers {
        id: timers
        onFinished: (kind, message) => {
            sounds.play(kind === "timer" ? "finish" : "done")
            win.showNotice(kind === "focus" ? Ui.icons.focus : Ui.icons.timer, message, "", Ui.accent, 7000, null, true)
        }
    }
    // The phone sees the timers, starts them, and dresses Nilo from the same wardrobe.
    Binding {
        target: phoneDesk
        property: "timers"
        value: ({ timerEnd: timers.timerEnd, timerLeft: timers.timerLeft, timerSet: timers.timerSet,
                  focusEnd: timers.focusEnd, focusLeft: timers.focusLeft, round: timers.round, rounds: timers.rounds,
                  onBreak: timers.onBreak, named: timers.named })
    }
    Binding { target: phoneDesk; property: "heads"; value: Ui.heads }
    Binding { target: phoneDesk; property: "outfits"; value: Ui.outfits }
    Connections {
        target: phoneDesk
        function onTimerAsked(action, asked) {
            switch (action) {
            case "start": timers.startTimer(); break
            case "pause": if (timers.timerRunning) timers.pauseTimer(); break
            case "reset": timers.resetTimer(); break
            case "set": timers.resetTimer(); timers.setTimer(asked.seconds || 300); timers.startTimer(); break
            case "focus": if (!timers.focusRunning) timers.startFocus(); break
            case "focusPause": if (timers.focusRunning) timers.pauseFocus(); break
            case "focusStop": timers.stopFocus(); break
            case "add": timers.addNamed(asked.name || "", Math.max(1, asked.minutes || 5)); break
            case "remove": timers.removeNamed(asked.id); break
            }
        }
    }
    // what the resting pill shows besides Nilo
    readonly property var restItems: prefs.longPill ? prefs.longPillItems
                                   : (prefs.pillClock ? ["clock"] : []).concat(prefs.pillItems)
    Binding {
        target: systemStats; property: "light"
        value: win.mode === "rest" && win.restItems.some(i => i === "cpu" || i === "memory" || i === "network")
    }
    onRestItemsChanged: if (restItems.indexOf("weather") >= 0) weather.want()
    property date clockNow: new Date()
    Timer {
        // the clock in the pill: once a minute, on the minute, only while shown
        running: win.mode === "rest" && win.restItems.some(i => i === "clock" || i === "date")
        repeat: true
        triggeredOnStart: true
        interval: 60000 - (Date.now() % 60000) + 50
        onTriggered: { win.clockNow = new Date(); interval = 60000 - (Date.now() % 60000) + 50 }
    }
    // { icon, text } for an item of the resting pill
    function pillItem(name) {
        switch (name) {
        case "clock": return { icon: "", text: clockNow.toLocaleTimeString(Qt.locale(shell.language === "ar" ? "ar_MA" : (shell.language || Qt.locale().name)), Ui.timeFormat()) }
        case "date": return { icon: "", text: clockNow.toLocaleDateString(Qt.locale(shell.language === "ar" ? "ar_MA" : (shell.language || Qt.locale().name)), "ddd d MMM") }
        case "weather": return weather.ready ? { icon: Ui.icons[weather.icon(weather.code, weather.day)], text: weather.temperature + "°" } : null
        case "battery": return power.hasBattery ? { icon: power.charging ? Ui.icons.bolt : Ui.icons.battery, text: power.percent + "%" } : null
        case "cpu": return { icon: Ui.icons.cpu, text: Math.round(systemStats.cpu) + "%" }
        case "memory": return { icon: Ui.icons.memory, text: Math.round(systemStats.memory) + "%" }
        case "network": return { icon: Ui.icons.down, text: systemStats.rate(systemStats.download) }
        case "music": return music.playing && music.title ? { icon: Ui.icons.music, text: music.title } : null
        case "timer": return timers.anyRunning ? { icon: Ui.icons.timer, text: timers.bubbleText } : null
        }
        return null
    }
    // hide while a game or a video is fullscreen (requests still come through)
    readonly property bool fullscreenApp: prefs.hideOnFullscreen && activeWindow.fullscreen && !hasRequests && !dictating
    // What Nilo wears: your pick, or the season's (headphones while music plays).
    readonly property string head: Ui.headFor(shell.head, music.playing && shell.showMusic)
    readonly property string outfit: Ui.outfitChoice(shell.outfit)
    property bool showWardrobe: false
    function openWardrobe() { showWardrobe = true; openIsland("agents", true) }
    readonly property string mode: leaving ? "hidden"
                                 : farewell ? "greeting"
                                 : fullscreenApp ? "hidden"
                                 : dictating ? "dictation"
                                 : (hoverOpen || pinned || hasRequests) ? "open"
                                 : greeting ? "greeting"
                                 : notice ? "notice"
                                 : (activeMood || callingYou || (peek && !resting)) ? "compact"
                                 : resting ? "rest" : "hidden"
    // The window only takes the pointer inside the island (its input region),
    // so "hovered anywhere in the window" is "on the island" — buttons, cards
    // and the chat field included. An open popup (the model menu) counts too.
    readonly property bool pointerIn: rootHover.hovered || dropArea.containsDrag || chatPane.menuOpen

    function openIsland(which, pin) {
        if (which) tab = which
        pinned = pin
        hoverOpen = true
        if (tab === "chat") focusChat()
    }
    // filled in by the fullscreen player and the control centers
    function openFullscreenPlayer() { closeIsland(); fullscreenPlayer.open() }
    function openControl(name) {}
    function closeIsland() {
        showWardrobe = false
        pinned = false
        hoverOpen = false
        peek = false
        shell.setKeyboard(false)
    }
    function focusChat() {
        shell.setKeyboard(true)
        Qt.callLater(() => chatPane.input.forceActiveFocus())
    }

    onPointerInChanged: {
        stir()
        if (pointerIn) {
            closeTimer.stop()
            peek = true
            if (mode !== "open") openTimer.restart()
        } else {
            openTimer.stop()
            closeTimer.restart()
        }
    }
    onModeChanged: {
        updateMask()
        if (mode !== "rest") stir()
        if (mode === "open") { sounds.play("pop"); planUsage.refresh(60000) }
        if (mode !== "open") shell.setKeyboard(false)
    }
    onTabChanged: if (tab === "chat" && mode === "open") focusChat()
    // ------------------------------------------------------------ expressions
    // A poke never sounds the same twice; too many and Nilo is dizzy, and says so.
    function pokeSound(pokes) {
        if (pokes === 0) return "dizzy"
        return ["poke", "ouch", "giggle"][Math.floor(Math.random() * 3)]
    }
    property bool dizzyNotice: false
    function gotDizzy() { dizzyNotice = true; dizzyNoticeTimer.restart() }
    Timer { id: dizzyNoticeTimer; interval: 2600; onTriggered: win.dizzyNotice = false }

    // Ten quiet minutes in the resting pill and Nilo dozes off; anything wakes it.
    property bool asleep: false
    property double lastActivity: Date.now()
    function stir() {
        lastActivity = Date.now()
        if (!asleep) return
        asleep = false
        sounds.play("yawn")
        restMascot.express("yawn", 1300)
    }
    Timer {
        interval: 60000
        repeat: true
        running: !win.asleep
        onTriggered: if (win.mode === "rest" && win.mood === "idle" && Date.now() - win.lastActivity > 10 * 60000) {
            win.asleep = true
            sounds.play("snore")
        }
    }
    onDictatingChanged: stir()

    // After the shell has set up the surface, so the pill takes the pointer at once.
    Component.onCompleted: { Qt.callLater(updateMask); greetAtStart.start() }

    // ------------------------------------------------------------ greeting
    // Nilo says hello when it starts: the island opens, light bursts out of it,
    // Nilo pops up, smiles and waves, then the island goes back to what it was.
    // A request or a dictation comes first; a click skips it.
    property bool greeting: false
    property int greetBurst: 0
    function greet() { greetFx.restart() }
    function endGreeting() { greetFx.stop(); sounds.stop("greet"); helloMascot.mood = "idle"; greeting = false }
    Timer { id: greetAtStart; interval: 600; onTriggered: if (shell.greeting) win.greet() }
    SequentialAnimation {
        id: greetFx
        // The "greet" sound follows the whole greeting: change a step here, change Sounds.cpp too.
        ScriptAction { script: { helloMascot.scale = 0; helloMascot.opacity = 0; helloMascot.mood = "idle"; win.greeting = true; sounds.play("greet") } }
        // let the island open first
        PauseAnimation { duration: 280 }
        ScriptAction { script: win.greetBurst++ }
        ParallelAnimation {
            NumberAnimation { target: helloMascot; property: "scale"; from: 0.2; to: 1; duration: 520; easing.type: Easing.OutBack; easing.overshoot: 2 }
            NumberAnimation { target: helloMascot; property: "opacity"; from: 0; to: 1; duration: 180 }
        }
        PauseAnimation { duration: 150 }
        ScriptAction { script: helloMascot.mood = "happy" }
        PauseAnimation { duration: 850 }
        ScriptAction { script: { helloMascot.mood = "idle"; helloMascot.wave() } }
        PauseAnimation { duration: 1500 }
        ScriptAction { script: win.greeting = false }
    }

    // ------------------------------------------------------------ farewell
    // Quitting Nilo for good: the island opens, Nilo waves goodbye, smiles,
    // then shrinks into the light, the island closes, and Nilo quits.
    // A click quits at once. The "bye" sound follows it (Sounds.cpp).
    property bool farewell: false
    property bool leaving: false
    property int byeBurst: 0
    function sayGoodbye() {
        if (farewell) { shell.quitNow(); return }
        greetFx.stop(); sounds.stop("greet")
        settings.close()
        hoverOpen = false; pinned = false
        farewellFx.restart()
    }
    Connections { target: shell; function onFarewellRequested() { win.sayGoodbye() } }
    SequentialAnimation {
        id: farewellFx
        // The "bye" sound follows these steps: change one here, change Sounds.cpp too.
        ScriptAction { script: { helloMascot.scale = 0; helloMascot.opacity = 0; helloMascot.mood = "idle"; win.farewell = true; sounds.play("bye") } }
        PauseAnimation { duration: 180 }
        ParallelAnimation {
            NumberAnimation { target: helloMascot; property: "scale"; from: 0.3; to: 1; duration: 320; easing.type: Easing.OutBack }
            NumberAnimation { target: helloMascot; property: "opacity"; from: 0; to: 1; duration: 140 }
        }
        ScriptAction { script: helloMascot.wave() }
        PauseAnimation { duration: 1500 }
        ScriptAction { script: helloMascot.express("wink", 600) }
        PauseAnimation { duration: 450 }
        // into the light
        ScriptAction { script: win.byeBurst++ }
        ParallelAnimation {
            NumberAnimation { target: helloMascot; property: "scale"; to: 0; duration: 460; easing.type: Easing.InBack; easing.overshoot: 2.2 }
            NumberAnimation { target: helloMascot; property: "rotation"; from: 0; to: -200; duration: 460; easing.type: Easing.InQuad }
            SequentialAnimation {
                PauseAnimation { duration: 300 }
                NumberAnimation { target: helloMascot; property: "opacity"; to: 0; duration: 160 }
            }
        }
        PauseAnimation { duration: 120 }
        ScriptAction { script: win.leaving = true }   // the island closes
        PauseAnimation { duration: 480 }
        ScriptAction { script: shell.quitNow() }
    }

    Timer { id: openTimer; interval: 260; onTriggered: { win.tab = win.autoTab(); win.hoverOpen = true } }

    // ------------------------------------------------------------ which page opens
    // Music playing: the island opens on the Music page. Your agents come
    // first, though: while a Claude session works, waits for you or asks
    // something, it opens on Agents, where the music card stays on top, and
    // the pill shows the song.
    readonly property bool agentsBusy: hasRequests || hub.workingCount > 0 || callingYou || mood === "waiting"
    readonly property bool musicPlaying: shell.showMusic && music.playing
    function autoTab() {
        if (agentsBusy) return "agents"
        if (musicPlaying) return "media"
        return tab === "media" || tab === "palette" ? "agents" : tab
    }
    // A song starts while the island is open and your agents are quiet: go to it,
    // unless you're typing in the chat.
    onMusicPlayingChanged: {
        if (!musicPlaying || mode !== "open" || agentsBusy) return
        if (tab === "chat" && chatPane.input.activeFocus) return
        tab = "media"
    }
    // An agent needs you while the Music page shows: back to Agents.
    onAgentsBusyChanged: if (agentsBusy && mode === "open" && tab === "media") tab = "agents"
    Timer {
        id: closeTimer
        interval: 600
        onTriggered: {
            // Typing in the chat keeps it open; so does an explicit pin, or a field with something in it.
            const field = win.activeFocusItem
            if (field && field.keepsOpen && field.text.length > 0) return
            if (win.pinned || (win.tab === "chat" && chatPane.input.activeFocus && chatPane.input.text.length > 0)) return
            win.hoverOpen = false
            win.peek = false
        }
    }

    Connections {
        target: shell
        function onToggleRequested() { win.mode === "open" ? win.closeIsland() : win.openIsland("agents", true) }
        function onChatRequested() { win.openIsland("chat", true) }
        function onSettingsRequested() { settings.show(); settings.raise(); settings.requestActivate() }
        function onResurfaced() { win.updateMask() }
    }
    Connections {
        target: hub
        function onSessionFinished() { win.finished() }
        function onAttention() { win.needsYou() }
        function onWaitingForYou() { win.callingYou = true; callTimer.restart(); win.needsYou() }
        function onPromptSubmitted() { win.callingYou = false }
        function onStateChanged() { win.stir() }
    }

    // ------------------------------------------------------------ reactions
    // Claude finished: green ripple, sparkles, Nilo spins. Claude needs you:
    // the island shakes, amber ripples, Nilo wears a "!".
    property real shakeX: 0
    property int burst: 0
    Timer { id: callTimer; interval: 8000; onTriggered: win.callingYou = false }
    Timer { id: previewTimer; interval: 4500; onTriggered: win.previewMood = "" }
    // Let the island reach its new size first, so the effects start from Nilo.
    Timer { id: finishLater; interval: 260; onTriggered: { finishFx.restart(); win.burst++; miniMascot.celebrate(); mascot.celebrate() } }
    Timer { id: needsLater; interval: 120; onTriggered: needsFx.restart() }
    function finished() { finishLater.restart() }
    function needsYou() { needsLater.restart() }
    function previewFinished() {
        previewMood = "happy"; previewTimer.restart()
        sounds.play("finish"); finished()
    }
    function previewNeedsYou() {
        callingYou = true; callTimer.restart()
        sounds.play("needs"); needsYou()
    }

    SequentialAnimation {
        id: finishFx
        ScriptAction { script: ripple.tint = Ui.good }
        ParallelAnimation {
            NumberAnimation { target: ripple; property: "scale"; from: 1; to: 1.22; duration: 760; easing.type: Easing.OutCubic }
            NumberAnimation { target: ripple; property: "opacity"; from: 0.95; to: 0; duration: 760; easing.type: Easing.InQuad }
        }
        ParallelAnimation {
            NumberAnimation { target: ripple; property: "scale"; from: 1; to: 1.22; duration: 760; easing.type: Easing.OutCubic }
            NumberAnimation { target: ripple; property: "opacity"; from: 0.6; to: 0; duration: 760; easing.type: Easing.InQuad }
        }
    }
    SequentialAnimation {
        id: needsFx
        ScriptAction { script: ripple.tint = Ui.warn }
        SequentialAnimation {
            NumberAnimation { target: win; property: "shakeX"; to: -8; duration: 45; easing.type: Easing.OutQuad }
            NumberAnimation { target: win; property: "shakeX"; to: 8; duration: 80; easing.type: Easing.InOutQuad }
            NumberAnimation { target: win; property: "shakeX"; to: -6; duration: 70; easing.type: Easing.InOutQuad }
            NumberAnimation { target: win; property: "shakeX"; to: 5; duration: 65; easing.type: Easing.InOutQuad }
            NumberAnimation { target: win; property: "shakeX"; to: -2; duration: 55; easing.type: Easing.InOutQuad }
            NumberAnimation { target: win; property: "shakeX"; to: 0; duration: 45; easing.type: Easing.OutQuad }
        }
        SequentialAnimation {
            loops: 3
            ParallelAnimation {
                NumberAnimation { target: ripple; property: "scale"; from: 1; to: 1.16; duration: 900; easing.type: Easing.OutCubic }
                NumberAnimation { target: ripple; property: "opacity"; from: 0.9; to: 0; duration: 900; easing.type: Easing.InQuad }
            }
            PauseAnimation { duration: 250 }
        }
    }

    // ------------------------------------------------------------ pages
    readonly property var allPages: [
        { id: "agents", icon: Ui.icons.agents, label: qsTr("Agents") },
        { id: "chat", icon: Ui.icons.chat, label: qsTr("Chat") },
        { id: "media", icon: Ui.icons.music, label: qsTr("Music") },
        { id: "today", icon: Ui.icons.today, label: qsTr("Today") },
        { id: "controls", icon: Ui.icons.sliders, label: qsTr("Controls") },
        { id: "system", icon: Ui.icons.system, label: qsTr("System") },
        { id: "tools", icon: Ui.icons.tools, label: qsTr("Tools") }
    ]
    // in your order, without those you hid
    readonly property var shownPages: {
        const known = options.pages.map(id => allPages.find(p => p.id === id)).filter(p => p)
        return known.concat(allPages.filter(p => known.indexOf(p) < 0)).filter(p => p.id === "agents" || options.hiddenPages.indexOf(p.id) < 0)
    }
    function turnPage(step) {
        const ids = shownPages.map(p => p.id)
        tab = ids[(ids.indexOf(tab) + step + ids.length) % ids.length]
    }

    // ------------------------------------------------------------ geometry
    readonly property real targetW: mode === "open" ? Ui.openWidth
                                   : mode === "greeting" ? 340
                                   : mode === "compact" ? Math.max(232, Math.min(470, compactRow.implicitWidth + 30))
                                   : mode === "dictation" ? Math.max(200, Math.min(520, dictationBar.implicitWidth + 32))
                                   : mode === "rest" ? Math.max(232, Math.min(prefs.longPill ? 660 : 470, restRow.implicitWidth + 30))
                                   : mode === "notice" ? Math.max(232, Math.min(520, noticeRow.implicitWidth + 30))
                                   : 160
    readonly property real targetH: mode === "open" ? Math.min(win.maxOpenH, Math.max(openCol.implicitHeight + 28, sideNav.active ? sideNav.y - Ui.inset.top + sideNav.height + 10 : 0) + Ui.inset.top + Ui.inset.bottom)
                                   : mode === "greeting" ? 148
                                   : mode === "compact" || mode === "dictation" ? Ui.compactHeight
                                   : mode === "rest" || mode === "notice" ? Ui.compactHeight : 0
    property real bodyW: targetW
    property real bodyH: targetH
    // what the open island keeps for its frame, its header and its pages' names
    readonly property real chrome: 76 + Ui.inset.top + Ui.inset.bottom + (Ui.navPlace === "side" ? 0 : topNav.active ? topNav.implicitHeight : bottomNav.implicitHeight)
    // the island springs to its new size; with reduce motion it simply eases there
    Behavior on bodyW { enabled: !Ui.reduceMotion; SpringAnimation { spring: Ui.spring + 0.2; damping: Ui.damping - 0.01; epsilon: 0.3 } }
    Behavior on bodyH { enabled: !Ui.reduceMotion; SpringAnimation { spring: Ui.spring - 0.2; damping: Ui.damping + 0.01; epsilon: 0.3 } }
    onBodyWChanged: updateMask()
    onBodyHChanged: updateMask()

    function updateMask() {
        if (mode === "hidden" && bodyH < 2) {
            shell.setInputRect(Qt.rect(width / 2 - 150, 0, 300, 4))
            return
        }
        const w = Math.max(bodyW, targetW) + 4, h = Math.max(bodyH, targetH) + 4
        shell.setInputRect(Qt.rect((width - w) / 2, 0, w, h + Ui.lift))
    }

    // ------------------------------------------------------------ scene
    Item {
        id: root
        anchors.fill: parent

        HoverHandler { id: rootHover }

        DropArea {
            id: dropArea
            anchors.fill: parent
            // Into the chat when it's open; anywhere else, onto the shelf.
            onEntered: (drag) => {
                drag.accept(Qt.CopyAction)
                win.openIsland(win.mode === "open" && win.tab === "chat" ? "chat" : "tools", true)
            }
            onDropped: (drop) => {
                if (win.tab === "chat") {
                    for (const u of drop.urls) chat.attach(u)
                } else {
                    tools.addToShelf(drop.urls, drop.hasText ? drop.text : "")
                }
                drop.accept(Qt.CopyAction)
                sounds.play("pop")
                mascot.poke()
            }
        }

        // Liquid glass under the shape: the island's visible part (its top
        // is the screen edge), following the body as it springs.
        LiquidGlass {
            id: liquidGlass
            x: body.x
            y: body.y
            width: body.width
            height: body.height
            radius: body.radius
            hung: !Ui.floating
            opacity: body.opacity
            active: Ui.seeThrough && ["notch", "panel"].indexOf(Ui.look.frame) >= 0 && win.visible && win.mode !== "hidden" && win.bodyH > 2
            interval: win.mode === "open" ? 33 : 50
            pointerIn: rootHover.hovered
            pointer: rootHover.hovered ? mapFromItem(root, rootHover.point.position.x, rootHover.point.position.y) : Qt.point(0, 0)
            transform: Translate { x: win.shakeX }
        }

        // The ripple behind the shape (tinted by the reaction playing).
        Rectangle {
            id: ripple
            property color tint: Ui.good
            readonly property real over: Ui.floating ? 0 : body.radius   // above the screen's edge
            x: body.x; y: body.y - over
            width: body.width; height: body.height + over
            radius: body.radius
            color: "transparent"
            border.width: 2.5
            border.color: tint
            opacity: 0
            visible: opacity > 0
            transformOrigin: Item.Top
            transform: Translate { x: win.shakeX }
        }

        // The shape, as the theme draws it.
        IslandFrame {
            id: body
            x: (win.width - win.bodyW) / 2
            y: Ui.lift
            width: win.bodyW
            height: Math.max(0, win.bodyH)
            opacity: win.bodyH > 1 ? 1 : 0
            open: win.mode === "open" || win.mode === "greeting" && kind !== "console"
            live: win.mode === "open"
            shown: win.mode !== "hidden"
            rimLit: win.hasRequests || win.callingYou || win.mood === "happy"
            rim: win.hasRequests || win.callingYou ? Ui.soft(Ui.warn, 0.55)
               : win.mood === "happy" ? Ui.soft(Ui.good, 0.55)
               : Ui.soft(Ui.niloColor(hub.headlineColor), 0.22)
            lamp: win.mode === "open" ? Qt.point(openCol.x + 20, openCol.y + 20) : win.mode === "greeting" ? Qt.point(width / 2, height / 2) : Qt.point(28, height / 2)
            head: topNav.active ? openCol.y + topNav.y + topNav.height + 6 : 60
            transform: Translate { x: win.shakeX }

            onTurned: (step) => win.turnPage(step)
            onScrolled: (step) => {
                const page = win.tab === "agents" ? agentsScroll : pageScroll
                page.contentY = Math.max(0, Math.min(page.contentHeight - page.height, page.contentY + step * 90))
            }
            onPressedA: hub.allowTop()
            onPressedB: hub.denyTop()
            onSelectPressed: win.tab = "chat"
            onStartPressed: shell.settingsRequested()

            TapHandler {
                enabled: win.mode === "compact" || win.mode === "rest"
                onTapped: win.openIsland(win.autoTab(), false)
            }
        }

        // Everything inside the shape, clipped to it.
        Item {
            id: clipper
            x: body.x
            y: body.y
            width: body.width
            height: body.height
            clip: true
            transform: Translate { x: win.shakeX }

            // ---------------- greeting
            Item {
                id: greetLayer
                anchors.fill: parent
                opacity: win.mode === "greeting" ? 1 : 0
                visible: opacity > 0
                Behavior on opacity { OpacityAnimator { duration: win.mode === "greeting" ? 200 : 260 } }

                // a field of light bursting out of Nilo, then drifting away
                Repeater {
                    model: 30
                    Rectangle {
                        id: star
                        required property int index
                        readonly property real angle: index * 2.399963 // the golden angle: an even spread
                        readonly property real reach: 46 + (index * 37 % 120)
                        readonly property real cx: greetLayer.width / 2
                        readonly property real cy: greetLayer.height / 2 + 6
                        width: index % 5 === 0 ? 4 : 2.5
                        height: width
                        radius: width / 2
                        color: index % 3 === 0 ? Ui.accent : index % 3 === 1 ? (Ui.light ? Ui.info : Ui.glow) : Ui.text
                        x: cx; y: cy
                        opacity: 0
                        Connections { target: win; function onGreetBurstChanged() { if (!Ui.reduceMotion) starFly.restart() } }
                        // goodbye: the light gathers back into Nilo
                        Connections { target: win; function onByeBurstChanged() { starFly.stop(); if (!Ui.reduceMotion) starIn.restart() } }
                        SequentialAnimation {
                            id: starIn
                            PauseAnimation { duration: (star.index % 6) * 25 }
                            ParallelAnimation {
                                NumberAnimation { target: star; property: "x"; from: star.cx + Math.cos(star.angle) * star.reach * 1.5; to: star.cx; duration: 520; easing.type: Easing.InCubic }
                                NumberAnimation { target: star; property: "y"; from: star.cy + Math.sin(star.angle) * star.reach * 0.55; to: star.cy; duration: 520; easing.type: Easing.InCubic }
                                SequentialAnimation {
                                    NumberAnimation { target: star; property: "opacity"; from: 0; to: 0.95; duration: 160 }
                                    PauseAnimation { duration: 260 }
                                    NumberAnimation { target: star; property: "opacity"; to: 0; duration: 100 }
                                }
                            }
                        }
                        SequentialAnimation {
                            id: starFly
                            PauseAnimation { duration: (star.index % 6) * 40 }
                            ParallelAnimation {
                                NumberAnimation { target: star; property: "x"; from: star.cx; to: star.cx + Math.cos(star.angle) * star.reach * 1.5; duration: 1700; easing.type: Easing.OutCubic }
                                NumberAnimation { target: star; property: "y"; from: star.cy; to: star.cy + Math.sin(star.angle) * star.reach * 0.55; duration: 1700; easing.type: Easing.OutCubic }
                                SequentialAnimation {
                                    NumberAnimation { target: star; property: "opacity"; to: 0.95; duration: 120 }
                                    PauseAnimation { duration: 500 }
                                    NumberAnimation { target: star; property: "opacity"; to: 0; duration: 1080; easing.type: Easing.InQuad }
                                }
                            }
                        }
                    }
                }

                Mascot {
                    id: helloMascot
                    size: 64
                    anchors.centerIn: parent
                    anchors.verticalCenterOffset: 8
                    color: Ui.nilo
                    head: win.head
                    outfit: win.outfit
                    alive: win.mode === "greeting"
                    scale: 0
                    opacity: 0
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 9
                    text: qsTr("See you soon!")
                    color: Ui.text
                    font.pixelSize: Ui.body
                    font.weight: Font.DemiBold
                    opacity: win.farewell && !win.leaving && helloMascot.scale > 0.6 ? 1 : 0
                    Behavior on opacity { NumberAnimation { duration: 220 } }
                }
                TapHandler { onTapped: win.farewell ? shell.quitNow() : win.endGreeting() }
            }

            // ---------------- compact
            Item {
                anchors.fill: parent
                opacity: win.mode === "compact" ? 1 : 0
                visible: opacity > 0
                Behavior on opacity { OpacityAnimator { duration: win.mode === "compact" ? 220 : 90 } }

                Row {
                    id: compactRow
                    anchors.centerIn: parent
                    anchors.verticalCenterOffset: 1
                    spacing: 9

                    Mascot {
                        id: miniMascot
                        size: 24
                        anchors.verticalCenter: parent.verticalCenter
                        color: Ui.niloColor(hub.headlineColor)
                        mood: win.mood === "idle" ? (win.callingYou ? "waiting" : "idle") : win.mood
                        badge: win.mood === "alert" || win.callingYou
                        head: win.head
                        outfit: win.outfit
                        onWardrobeRequested: win.openWardrobe()
                        dancing: win.dancing && win.mode === "compact" && win.mood === "idle"
                        alive: win.mode === "compact"
                        pettable: true
                        onPoked: sounds.play(win.pokeSound(pokes))
                        onGotDizzy: win.gotDizzy()
                        onPetted: sounds.play("love")
                        onWinked: sounds.play("wink")
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: hub.headlineAgent || "Nilo"
                        color: Ui.text
                        font.pixelSize: Ui.body
                        font.weight: Font.DemiBold
                        width: Math.min(implicitWidth, 130)
                        elide: Text.ElideRight
                    }
                    Text {
                        id: headlineText
                        anchors.verticalCenter: parent.verticalCenter
                        text: win.dizzyNotice ? qsTr("Too many pokes! Back in three…")
                            : win.mood === "happy" ? qsTr("Done")
                            : win.callingYou && win.mood !== "alert" ? qsTr("Waiting for you")
                            : win.mood === "alert" && !hub.headline ? qsTr("Needs you")
                            : hub.headline || (hub.sessions.count ? (hub.sessions.count === 1 ? qsTr("1 session") : hub.sessions.count === 2 ? qsTr("2 sessions") : qsTr("%n sessions", "", hub.sessions.count)) : qsTr("Hi!"))
                        color: win.mood === "happy" ? Ui.good : win.mood === "alert" || win.callingYou ? Ui.warn : Ui.dim
                        Behavior on color { ColorAnimation { duration: 250 } }
                        font.pixelSize: Ui.body
                        width: Math.min(implicitWidth, 230)
                        elide: Text.ElideRight
                        // fade in when the activity changes
                        onTextChanged: headlineFade.restart()
                        OpacityAnimator { id: headlineFade; target: headlineText; from: 0.25; to: 1; duration: 200 }
                    }
                    // working dots
                    Row {
                        id: dots
                        // Stepped, not animated: they run for hours, and an animation
                        // redraws the island at the screen's full rate.
                        property int lit: 0
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 3
                        visible: win.mood === "working"
                        Timer {
                            running: win.mode === "compact" && win.mood === "working" && !Ui.reduceMotion
                            interval: 325
                            repeat: true
                            onTriggered: {
                                dots.lit = (dots.lit + 1) % 5
                                interval = Ui.untilMark(325)   // in the same frame as Nilo's eyes
                            }
                        }
                        Repeater {
                            model: 3
                            Rectangle {
                                required property int index
                                width: 4; height: 4; radius: 2; color: Ui.niloColor(hub.headlineColor)
                                opacity: Ui.reduceMotion ? 0.7 : [1, 0.55, 0.2][Math.min(2, (dots.lit - index + 5) % 5)]
                            }
                        }
                    }
                    Icon {
                        anchors.verticalCenter: parent.verticalCenter
                        visible: win.mood === "happy"
                        path: Ui.icons.check
                        tint: Ui.good
                        size: 16
                        stroke: 2.4
                    }
                    TimerBubble {}
                }
            }

            // ---------------- notice
            Item {
                anchors.fill: parent
                opacity: win.mode === "notice" ? 1 : 0
                visible: opacity > 0
                Behavior on opacity { OpacityAnimator { duration: win.mode === "notice" ? 200 : 90 } }
                Row {
                    id: noticeRow
                    anchors.centerIn: parent
                    anchors.verticalCenterOffset: 1
                    spacing: 9
                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 24; height: 24; radius: Ui.rc(24)
                        color: win.notice ? Qt.rgba(win.notice.tint.r, win.notice.tint.g, win.notice.tint.b, 0.22) : "transparent"
                        Icon { anchors.centerIn: parent; path: win.notice ? win.notice.icon : ""; size: 14; tint: win.notice ? win.notice.tint : Ui.text }
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: win.notice ? win.notice.title : ""
                        color: Ui.text
                        font.pixelSize: Ui.body
                        font.weight: Font.DemiBold
                        width: Math.min(implicitWidth, 200)
                        elide: Text.ElideRight
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        visible: text.length > 0
                        text: win.notice ? win.notice.text : ""
                        color: Ui.dim
                        font.pixelSize: Ui.body
                        width: Math.min(implicitWidth, 240)
                        elide: Text.ElideRight
                        maximumLineCount: 1
                    }
                }
                TapHandler { onTapped: { const act = win.noticeAct; win.notice = null; if (act) act() } }
            }

            // ---------------- rest
            Item {
                anchors.fill: parent
                opacity: win.mode === "rest" ? 1 : 0
                visible: opacity > 0
                Behavior on opacity { OpacityAnimator { duration: win.mode === "rest" ? 240 : 80 } }
                Row {
                    id: restRow
                    anchors.centerIn: parent
                    anchors.verticalCenterOffset: 1
                    spacing: 9
                    Mascot {
                        id: restMascot
                        size: 24
                        anchors.verticalCenter: parent.verticalCenter
                        color: Ui.nilo
                        mood: win.asleep ? "sleeping" : win.mood === "waiting" ? "waiting" : "idle"
                        alive: false
                        blinks: win.mode === "rest"
                        head: win.head
                        outfit: win.outfit
                        onWardrobeRequested: win.openWardrobe()
                        dancing: win.dancing && win.mode === "rest"
                        badge: win.mood === "waiting"
                    }
                    // music playing: cover and track instead of the name
                    Rectangle {
                        visible: win.musicShown && !prefs.longPill
                        anchors.verticalCenter: parent.verticalCenter
                        width: 20; height: 20; radius: Ui.r(5)
                        color: Ui.line
                        clip: true
                        Image { anchors.fill: parent; source: win.musicShown ? music.artUrl : ""; fillMode: Image.PreserveAspectCrop; asynchronous: true; sourceSize: Qt.size(40, 40) }
                    }
                    Text {
                        visible: win.musicShown && !prefs.longPill
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.min(implicitWidth, 260)
                        elide: Text.ElideRight
                        textFormat: Text.StyledText
                        text: "<b>" + music.title.replace(/</g, "&lt;") + "</b>" + (music.artist ? "  <font color='" + Ui.hex(Ui.dim) + "'>" + music.artist.replace(/</g, "&lt;") + "</font>" : "")
                        color: Ui.text
                        font.pixelSize: Ui.body
                    }
                    Text {
                        visible: !win.musicShown && !prefs.longPill
                        anchors.verticalCenter: parent.verticalCenter
                        text: "Nilo"
                        color: Ui.text
                        font.pixelSize: Ui.body
                        font.weight: Font.DemiBold
                    }
                    Text {
                        visible: !win.musicShown && !prefs.longPill
                        anchors.verticalCenter: parent.verticalCenter
                        text: win.mood === "waiting" ? qsTr("Waiting for you")
                            : hub.sessions.count ? (hub.sessions.count === 1 ? qsTr("1 session") : hub.sessions.count === 2 ? qsTr("2 sessions") : qsTr("%n sessions", "", hub.sessions.count))
                            : qsTr("All quiet")
                        color: win.mood === "waiting" ? Ui.warn : Ui.dim
                        font.pixelSize: Ui.body
                    }
                    // the clock and the small items you picked
                    Repeater {
                        model: win.mode === "rest" || win.mode === "hidden" ? win.restItems : []
                        Row {
                            required property string modelData
                            readonly property var item: win.pillItem(modelData)
                            visible: item !== null
                            anchors.verticalCenter: parent ? parent.verticalCenter : undefined
                            spacing: 4
                            Rectangle { width: 1; height: 14; color: Ui.line; anchors.verticalCenter: parent.verticalCenter }
                            Item { width: 2; height: 1 }
                            Icon { visible: parent.item && parent.item.icon.length > 0; path: parent.item ? parent.item.icon : ""; size: 13; tint: Ui.dim; anchors.verticalCenter: parent.verticalCenter }
                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                text: parent.item ? parent.item.text : ""
                                width: Math.min(implicitWidth, 180)
                                elide: Text.ElideRight
                                color: modelData === "clock" ? Ui.text : Ui.dim
                                font.pixelSize: Ui.body
                                font.weight: modelData === "clock" ? Font.DemiBold : Font.Normal
                            }
                        }
                    }
                    TimerBubble { visible: timers.anyRunning && win.restItems.indexOf("timer") < 0 }
                    Text {
                        visible: hub.hasUsage && shell.showUsage
                        anchors.verticalCenter: parent.verticalCenter
                        text: Math.round(hub.fiveHour) + "%"
                        color: hub.fiveHour >= 90 ? Ui.bad : hub.fiveHour >= 70 ? Ui.warn : Ui.faint
                        font.pixelSize: Ui.small
                        font.weight: Font.Medium
                    }
                }
            }

            // ---------------- dictation
            Item {
                anchors.fill: parent
                opacity: win.mode === "dictation" ? 1 : 0
                visible: opacity > 0
                Behavior on opacity { OpacityAnimator { duration: win.mode === "dictation" ? 160 : 90 } }
                DictationBar {
                    id: dictationBar
                    anchors.centerIn: parent
                    anchors.verticalCenterOffset: 1
                    live: win.mode === "dictation"
                }
            }

            // ---------------- open
            Item {
                id: openLayer
                anchors.fill: parent
                opacity: win.mode === "open" ? 1 : 0
                visible: opacity > 0
                Behavior on opacity { OpacityAnimator { duration: win.mode === "open" ? 240 : 80 } }

                Component {
                    id: pageNav
                    PageNav {
                        pages: win.shownPages
                        current: win.tab
                        counts: ({ agents: hub.sessions.count })
                        onPicked: (id) => win.tab = id
                    }
                }
                Loader {
                    id: sideNav
                    active: Ui.navPlace === "side"
                    x: 8; y: openCol.y + 50
                    sourceComponent: pageNav
                }

                ColumnLayout {
                    id: openCol
                    readonly property real beside: sideNav.active ? 52 : 0
                    width: Ui.openWidth - 32 - 2 * Ui.inset.side - beside
                    x: (parent.width - width + beside) / 2
                    y: 12 + Ui.inset.top
                    spacing: 12

                    // header (above what follows, so its tooltips aren't covered)
                    RowLayout {
                        z: 5
                        Layout.fillWidth: true
                        spacing: 10

                        Mascot {
                            id: mascot
                            size: 40
                            color: Ui.niloColor(hub.headlineColor)
                            mood: win.mood === "idle" && win.tab === "chat" && chat.busy ? "thinking" : win.mood
                            badge: hub.requests.count > 0
                            head: wardrobePanel.tryingHead !== undefined ? Ui.headFor(wardrobePanel.tryingHead, true) : win.head
                            outfit: wardrobePanel.tryingOutfit !== undefined ? wardrobePanel.tryingOutfit : win.outfit
                            onWardrobeRequested: win.showWardrobe = !win.showWardrobe
                            dancing: win.dancing && win.mode === "open"
                            alive: win.mode === "open"
                            lookAt: rootHover.hovered ? mascot.mapFromItem(root, rootHover.point.position) : null
                            pettable: true
                            onPoked: sounds.play(win.pokeSound(pokes))
                            onGotDizzy: win.gotDizzy()
                            onPetted: sounds.play("love")
                            onWinked: sounds.play("wink")
                        }
                        ColumnLayout {
                            spacing: 0
                            Layout.fillWidth: true
                            Text {
                                text: win.dizzyNotice ? qsTr("Too many pokes!")
                                    : hub.requests.count ? qsTr("Nilo needs you") : hub.workingCount ? (hub.workingCount === 1 ? qsTr("1 agent working") : hub.workingCount === 2 ? qsTr("2 agents working") : qsTr("%n agents working", "", hub.workingCount)) : qsTr("All quiet")
                                color: hub.requests.count ? Ui.warn : Ui.text
                                Behavior on color { ColorAnimation { duration: 200 } }
                                font.pixelSize: Ui.title; font.family: Ui.headFont
                                font.weight: Font.DemiBold
                                // A long title (French, German…) shortens instead of
                                // widening the header, which pushed the whole island
                                // past its right edge.
                                elide: Text.ElideRight
                                // a line that starts with a Latin word would otherwise align left
                                horizontalAlignment: Text.AlignLeft
                                Layout.fillWidth: true
                            }
                            Text {
                                text: win.dizzyNotice ? qsTr("Back in three seconds.") : hub.headline || qsTr("Your agents show up here.")
                                color: Ui.dim
                                font.pixelSize: Ui.small
                                elide: Text.ElideRight
                                horizontalAlignment: Text.AlignLeft
                                Layout.fillWidth: true
                            }
                        }

                        Row {
                            spacing: 6
                            visible: hub.hasUsage && shell.showUsage
                            Layout.bottomMargin: 8
                            UsageRing { size: 28; label: "5h"; percent: hub.fiveHour; resetsAt: hub.fiveHourReset }
                            UsageRing { size: 28; label: "7d"; percent: hub.sevenDay; resetsAt: hub.sevenDayReset }
                        }

                        Row {
                            spacing: 6
                            IconButton {
                                icon: shell.alwaysShow ? Ui.icons.eye : Ui.icons.eyeOff
                                tip: shell.alwaysShow ? qsTr("Hide when idle") : qsTr("Always show")
                                onClicked: shell.alwaysShow = !shell.alwaysShow
                            }
                            IconButton {
                                visible: dictation.enabled
                                icon: Ui.icons.mic
                                tip: qsTr("Dictate")
                                onClicked: { win.closeIsland(); dictation.toggle() }
                            }
                            IconButton {
                                icon: sounds.muted ? Ui.icons.volumeOff : Ui.icons.volume
                                tip: sounds.muted ? qsTr("Sounds off") : qsTr("Sounds on")
                                active: sounds.muted
                                activeTint: Ui.faint
                                onClicked: sounds.muted = !sounds.muted
                            }
                            IconButton {
                                icon: Ui.icons.gear
                                tip: qsTr("Settings")
                                onClicked: shell.settingsRequested()
                            }
                        }
                    }

                    Loader {
                        id: topNav
                        z: 6   // its names show above it, over the header
                        active: Ui.navPlace === "top"
                        visible: active
                        Layout.fillWidth: true
                        sourceComponent: pageNav
                    }

                    // ---- agents: everything scrolls together once it's taller than the screen allows
                    Flickable {
                        id: agentsScroll
                        visible: win.tab === "agents"
                        Layout.fillWidth: true
                        Layout.preferredHeight: Math.min(agentsCol.implicitHeight, win.maxOpenH - win.chrome)
                        contentHeight: agentsCol.implicitHeight
                        clip: true
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar { policy: agentsScroll.contentHeight > agentsScroll.height ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff }

                    ColumnLayout {
                        id: agentsCol
                        width: agentsScroll.width
                        spacing: 8
                        // One of these panes at a time; the same button closes it.
                        function toggle(pane, side) {
                            const show = !pane.visible || (side && pane.side !== side)
                            newSession.visible = false; recap.visible = false
                            if (side) pane.side = side
                            pane.visible = show
                        }

                            // the wardrobe (right-click Nilo)
                            Rectangle {
                                visible: win.showWardrobe
                                Layout.fillWidth: true
                                implicitHeight: wardCol.implicitHeight + 24
                                radius: Ui.r(14)
                                border.width: Ui.edgeWidth
                                border.color: Ui.edge
                                color: Ui.card
                                Column {
                                    id: wardCol
                                    x: 12; y: 12
                                    width: parent.width - 24
                                    spacing: 10
                                    Item {
                                        width: parent.width; height: 20
                                        Text { text: qsTr("Wardrobe: rest on a piece to try it on"); color: Ui.text; font.pixelSize: Ui.body; font.weight: Font.DemiBold }
                                        IconButton {
                                            anchors.right: parent.right
                                            anchors.verticalCenter: parent.verticalCenter
                                            size: 24; iconSize: 13; filled: false
                                            icon: Ui.icons.close
                                            onClicked: win.showWardrobe = false
                                        }
                                    }
                                    Wardrobe {
                                        id: wardrobePanel
                                        width: parent.width
                                        tabs: true
                                        head: shell.head
                                        outfit: shell.outfit
                                        onHeadPicked: (id) => { shell.head = id; sounds.play("pop") }
                                        onOutfitPicked: (id) => { shell.outfit = id; sounds.play("pop") }
                                    }
                                }
                            }

                            MusicCard {
                                visible: shell.showMusic && music.available
                                Layout.fillWidth: true
                                live: win.mode === "open" && win.tab === "agents"
                            }

                            // start or find a session, and what they did
                            Row {
                                spacing: 6
                                PillButton { text: qsTr("New session"); implicitHeight: 26; checked: newSession.visible && newSession.side === "new"; tint: Ui.accent; onClicked: agentsCol.toggle(newSession, "new") }
                                PillButton { text: qsTr("Past sessions"); implicitHeight: 26; checked: newSession.visible && newSession.side === "old"; tint: Ui.accent; onClicked: agentsCol.toggle(newSession, "old") }
                                PillButton { text: qsTr("Recap"); implicitHeight: 26; checked: recap.visible; tint: Ui.accent; onClicked: agentsCol.toggle(recap, "") }
                            }
                            NewSession {
                                id: newSession
                                visible: false
                                Layout.fillWidth: true
                                onClosed: visible = false
                                onChatRequested: (title, text) => win.askAbout(title, text, "")
                            }
                            RecapCard { id: recap; visible: false; live: visible && win.mode === "open"; Layout.fillWidth: true }

                            // after the rename: the hooks still point at the old path
                            Rectangle {
                                visible: installer.needsUpdate || installer.outdated
                                Layout.fillWidth: true
                                implicitHeight: updRow.implicitHeight + 20
                                radius: Ui.r(12)
                                color: Ui.card
                                border.color: Qt.rgba(Ui.accent.r, Ui.accent.g, Ui.accent.b, 0.5)
                                RowLayout {
                                    id: updRow
                                    x: 12; y: 10; width: parent.width - 24
                                    Text {
                                        Layout.fillWidth: true
                                        wrapMode: Text.Wrap
                                        color: Ui.text
                                        font.pixelSize: Ui.small
                                        text: installer.outdated && !installer.needsUpdate ? qsTr("Nilo can do more with Claude Code now. Update the connection (you'll see the change first).")
                                            : qsTr("The hook path has changed since Nook. Update the Claude Code connection (you'll see the change first).")
                                    }
                                    PillButton {
                                        text: qsTr("Review…")
                                        primary: true
                                        tint: Ui.accent
                                        onClicked: { installer.prepare(true, true, true); settings.showReview(); shell.settingsRequested() }
                                    }
                                }
                            }

                            ListView {
                                id: requestList
                                Layout.fillWidth: true
                                Layout.preferredHeight: contentHeight
                                interactive: false
                                spacing: 8
                                model: hub.requests
                                delegate: RequestCard { live: win.mode === "open" }
                                add: Transition {
                                    ParallelAnimation {
                                        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 200 }
                                        NumberAnimation { property: "scale"; from: 0.92; to: 1; duration: 260; easing.type: Easing.OutBack }
                                    }
                                }
                                remove: Transition {
                                    ParallelAnimation {
                                        NumberAnimation { property: "opacity"; to: 0; duration: 160 }
                                        NumberAnimation { property: "scale"; to: 0.94; duration: 160 }
                                    }
                                }
                                displaced: Transition { NumberAnimation { property: "y"; duration: 220; easing.type: Easing.OutCubic } }
                            }

                            ListView {
                                id: sessionList
                                Layout.fillWidth: true
                                Layout.preferredHeight: contentHeight
                                interactive: false
                                spacing: 8
                                model: hub.sessions
                                delegate: SessionCard {
                                    live: win.mode === "open" && win.tab === "agents"
                                    onReviewRequested: (folder, sessionId) => { win.closeIsland(); reviewWindow.open(folder, sessionId) }
                                    onChatRequested: (sessionId) => win.askAboutSession(sessionId)
                                }
                                add: Transition {
                                    ParallelAnimation {
                                        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 220 }
                                        NumberAnimation { property: "x"; from: -20; to: 0; duration: 260; easing.type: Easing.OutCubic }
                                    }
                                }
                                remove: Transition { NumberAnimation { property: "opacity"; to: 0; duration: 160 } }
                                displaced: Transition { NumberAnimation { properties: "x,y"; duration: 240; easing.type: Easing.OutCubic } }
                                move: Transition { NumberAnimation { properties: "y"; duration: 240; easing.type: Easing.OutCubic } }
                            }

                            // empty state
                            ColumnLayout {
                                visible: hub.sessions.count === 0 && hub.requests.count === 0
                                Layout.fillWidth: true
                                Layout.topMargin: 6
                                Layout.bottomMargin: 6
                                spacing: 10
                                Text {
                                    Layout.fillWidth: true
                                    horizontalAlignment: Text.AlignHCenter
                                    wrapMode: Text.Wrap
                                    color: Ui.dim
                                    font.pixelSize: Ui.body
                                    text: installer.installed ? qsTr("No agent is running. Start Claude Code in a terminal and Nilo will follow it here.")
                                                              : qsTr("Connect Claude Code to see its sessions, approve its requests and answer its questions from here.")
                                }
                                PillButton {
                                    visible: !installer.installed
                                    Layout.alignment: Qt.AlignHCenter
                                    text: qsTr("Connect Claude Code…")
                                    primary: true
                                    tint: Ui.accent
                                    onClicked: { settings.page = 3; shell.settingsRequested() }
                                }
                            }
                    }
                    }

                    // ---- chat
                    ChatPane {
                        id: chatPane
                        live: win.mode === "open" && win.tab === "chat"
                        visible: win.tab === "chat"
                        Layout.fillWidth: true
                        Layout.preferredHeight: implicitHeight
                    }

                    // ---- do anything by name (Win+Alt+P)
                    CommandPalette {
                        id: palette
                        visible: win.tab === "palette"
                        live: visible && win.mode === "open"
                        timers: win.timerObject
                        Layout.fillWidth: true
                        onPageRequested: (name) => win.tab = name
                        onSettingsRequested: (page) => { win.closeIsland(); settings.page = page; shell.settingsRequested() }
                        onAskRequested: (text) => { win.openIsland("chat", true); chat.send(text) }
                        onNewSessionRequested: { win.tab = "agents"; newSession.side = "new"; newSession.visible = true }
                        onDone: win.closeIsland()
                    }

                    // ---- the other pages: each one works only while it shows
                    Flickable {
                        id: pageScroll
                        visible: ["media", "today", "controls", "system", "tools"].indexOf(win.tab) >= 0
                        Layout.fillWidth: true
                        Layout.preferredHeight: Math.min(pageLoader.item ? pageLoader.item.implicitHeight : 0, win.maxOpenH - win.chrome)
                        contentHeight: pageLoader.item ? pageLoader.item.implicitHeight : 0
                        clip: true
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar { policy: pageScroll.contentHeight > pageScroll.height ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff }
                        Loader {
                            id: pageLoader
                            width: pageScroll.width
                            // a page that isn't shown isn't even there: nothing of it runs
                            active: pageScroll.visible && win.mode === "open"
                            sourceComponent: win.tab === "media" ? mediaPage : win.tab === "today" ? todayPage
                                           : win.tab === "controls" ? controlsPage : win.tab === "system" ? systemPage
                                           : win.tab === "tools" ? toolsPage : null
                        }
                        Component { id: mediaPage; MediaPage { live: true; onFullscreenRequested: win.openFullscreenPlayer() } }
                        Component { id: todayPage; TodayPage { live: true } }
                        Component { id: controlsPage; ControlsPage { live: true; onOpenPage: (name) => win.openControl(name) } }
                        Component { id: systemPage; SystemPage { live: true } }
                        Component { id: toolsPage; ToolsPage { live: true; timers: win.timerObject } }
                    }

                    Loader {
                        id: bottomNav
                        z: 6
                        active: Ui.navPlace === "bottom"
                        visible: active
                        Layout.fillWidth: true
                        sourceComponent: pageNav
                    }
                }
            }
        }

        // Sparkles bursting out of Nilo when Claude finishes.
        Item {
            id: sparkles
            z: 50
            width: 1; height: 1
            Connections {
                target: win
                function onBurstChanged() {
                    const m = win.mode === "open" ? mascot : miniMascot
                    const c = m.mapToItem(root, m.width / 2, m.height / 2)
                    sparkles.x = c.x; sparkles.y = c.y
                }
            }
            Repeater {
                model: 14
                Rectangle {
                    id: dot
                    required property int index
                    readonly property real angle: (index / 14) * 2 * Math.PI + 0.3
                    readonly property real reach: 26 + (index % 3) * 9
                    width: index % 3 === 0 ? 6.5 : 4.5
                    height: width
                    radius: width / 2
                    color: [Ui.good, Ui.warn, Ui.accent, Ui.glow][index % 4]
                    opacity: 0
                    Connections { target: win; function onBurstChanged() { if (!Ui.reduceMotion) fly.restart() } }
                    ParallelAnimation {
                        id: fly
                        NumberAnimation { target: dot; property: "x"; from: -dot.width / 2; to: Math.cos(dot.angle) * dot.reach * 1.6 - dot.width / 2; duration: 760; easing.type: Easing.OutCubic }
                        NumberAnimation { target: dot; property: "y"; from: -dot.height / 2; to: Math.sin(dot.angle) * dot.reach - dot.height / 2; duration: 760; easing.type: Easing.OutCubic }
                        NumberAnimation { target: dot; property: "scale"; from: 1.4; to: 0.3; duration: 760 }
                        SequentialAnimation {
                            NumberAnimation { target: dot; property: "opacity"; to: 1; duration: 60 }
                            NumberAnimation { target: dot; property: "opacity"; to: 0; duration: 700; easing.type: Easing.InQuad }
                        }
                    }
                }
            }
        }

        Keys.onEscapePressed: win.closeIsland()
    }

    FullscreenPlayer { id: fullscreenPlayer }
    Dashboard {
        id: dashboard
        timers: win.timerObject
        onFullscreenRequested: { dashboard.close(); fullscreenPlayer.open() }
    }
    Connections { target: shell; function onDashboardRequested() { win.closeIsland(); dashboard.open() } }

    SettingsWindow {
        id: settings
        transientParent: null
        onPreviewFinished: win.previewFinished()
        onPreviewNeedsYou: win.previewNeedsYou()
        onPreviewGreeting: win.greet()
        onWelcomeRequested: welcome.open()
    }
}
