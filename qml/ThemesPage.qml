import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts
import QtQuick.Window
import "Themes.js" as Themes

// Settings → Themes. What you try is a draft, shown at once on a small island;
// Lumo itself changes when you apply it. A draft starts from a theme, takes any
// part of another, and can be saved as a theme of your own.
Item {
    id: page

    // ------------------------------------------------------------ the draft
    readonly property var worn: Themes.look(parse(looks.current))
    readonly property var mine: { const l = parse(looks.mine); return Array.isArray(l) ? l.map(Themes.look) : [] }
    property var draft: worn
    property bool dark: looks.dark          // the version seen and changed
    property int own: -1                    // the theme of yours it came from
    property string scene: "agents"
    property string backdrop: "plain"       // plain | wallpaper
    readonly property var spec: Themes.resolve(draft, dark)
    readonly property var wornSpec: Themes.resolve(worn, dark)
    readonly property bool dirty: JSON.stringify(draft) !== JSON.stringify(worn)
    readonly property bool customized: Themes.changed(draft) > 0
    readonly property var weak: Themes.checks(spec).filter(c => c.ratio < c.need)

    function parse(json) { try { return JSON.parse(json || "{}") } catch (e) { return {} } }
    Connections { target: looks; function onDarkChanged() { page.dark = looks.dark } }

    // ---- undo and redo; a slider's whole move is one step
    property var past: []
    property var future: []
    property string lastKey: ""
    property real lastTime: 0
    function put(look, key) {
        const next = Themes.look(look)
        if (JSON.stringify(next) === JSON.stringify(draft)) return
        const now = Date.now()
        if (!key || key !== lastKey || now - lastTime > 900) past = past.concat([{ draft: draft, own: own }]).slice(-60)
        lastKey = key || ""; lastTime = now
        future = []
        draft = next
    }
    function undo() { if (past.length) { future = future.concat([{ draft: draft, own: own }]); restore(past[past.length - 1]); past = past.slice(0, -1) } }
    function redo() { if (future.length) { past = past.concat([{ draft: draft, own: own }]); restore(future[future.length - 1]); future = future.slice(0, -1) } }
    function restore(step) { lastKey = ""; draft = step.draft; own = step.own }
    function set(key, value) { put(Themes.change(draft, { [key]: value }, dark), key) }
    function setAll(changes) { put(Themes.change(draft, changes, dark)) }
    function wear(look, index) { put(look); own = index === undefined ? -1 : index }
    function isChanged(key) { return draft.shared[key] !== undefined || draft[dark ? "dark" : "light"][key] !== undefined }
    function reset(key) {
        const l = Themes.look(draft)
        delete l.shared[key]; delete l[dark ? "dark" : "light"][key]
        put(l)
    }
    function apply() { looks.current = JSON.stringify(draft) }

    // ---- yours
    function keep(list) { looks.mine = JSON.stringify(list) }
    function save(name) {
        const look = Themes.look(Object.assign({}, draft, { name: name || suggestedName() }))
        const list = mine.concat([look])
        keep(list)
        put(look); own = list.length - 1
        note(qsTr("“%1” is in your themes.").arg(look.name))
    }
    function update() { const list = mine.slice(); list[own] = draft; keep(list); note(qsTr("“%1” is up to date.").arg(draft.name)) }
    function rename(name) {
        if (own < 0 || !name.trim()) return
        const list = mine.slice(); list[own] = Themes.look(Object.assign({}, list[own], { name: name.trim() })); keep(list)
        put(Object.assign({}, draft, { name: name.trim() }))
    }
    function remove(index) {
        const list = mine.slice(); list.splice(index, 1); keep(list)
        own = own === index ? -1 : own > index ? own - 1 : own
    }
    function suggestedName() {
        // “Zellige + Synthé”: the theme it starts from and what it borrows most
        const from = {}
        for (const p of Themes.parts) { const s = Themes.sourceOf(draft, p.id); if (s && s !== draft.base) from[s] = (from[s] || 0) + 1 }
        const other = Object.keys(from).sort((a, b) => from[b] - from[a])[0]
        const name = other ? themeName(draft.base) + " + " + themeName(other) : qsTr("My %1").arg(themeName(draft.base))
        let n = 1, out = name
        while (mine.some(l => l.name === out)) out = name + " " + (++n)
        return out
    }

    // ---- to and from others: a file, or a code to paste
    function code() { return "LUMO-" + Qt.btoa(encodeURIComponent(JSON.stringify(draft))) }
    function read(text) {
        const t = String(text || "").trim()
        let l = null
        try {
            l = JSON.parse(t.indexOf("LUMO-") === 0 ? decodeURIComponent(Qt.atob(t.slice(5))) : t)
            l = l && typeof l.base === "string" ? Themes.look(l) : null
        } catch (e) { l = null }
        if (!l) { note(qsTr("That isn't a Lumo theme.")); return }
        wear(l)
        note(qsTr("Here it is, in the preview. Apply it or save it to keep it."))
    }
    property string said: ""
    function note(text) { said = text; saidTimer.restart() }
    Timer { id: saidTimer; interval: 5000; onTriggered: page.said = "" }

    function accentOf(s) {
        return s.accentSource === "custom" ? s.customAccent : s.accentSource === "claude" ? "#D97757"
             : s.accentSource === "kde" ? prefs.desktopAccent : s.accentSource === "wallpaper" ? prefs.wallpaperAccent
             : s.accentSource === "album" && music.playing && music.hasColor ? music.color : s.accent
    }
    function dress(seed) {
        let l = draft
        for (const d of [true, false]) l = Themes.change(l, Object.assign({ accentSource: "theme" }, Themes.paletteFrom(Ui.hex(seed), d)), d)
        put(l)
    }

    // ------------------------------------------------------------ names
    readonly property var names: ({
        classic: qsTr("Classic"), veilleuse: qsTr("Night light"), zellige: qsTr("Zellige"), cartouche: qsTr("Cartridge"), windows: "Windows 11", tahoe: "macOS Tahoe",
        depenses: "Dépenses Tracker", ligne: qsTr("Metro line"), synthe: qsTr("Synth"), orbite: qsTr("Orbit"), glass: qsTr("Clear"), starfall: qsTr("Starfall"),
        // colorways
        moon: qsTr("Moon"), forest: qsTr("Forest"), rose: qsTr("Rose"), chefchaouen: "Chefchaouen", marrakech: "Marrakech", menthe: qsTr("Mint tea"), mint: qsTr("Mint"),
        arcade: qsTr("Arcade"), violet: qsTr("Violet"), sage: qsTr("Sage"), graphite: qsTr("Graphite"), sunset: qsTr("Sunset")
    })
    readonly property var hints: ({
        classic: qsTr("Lumo as you know it"), veilleuse: qsTr("Lumo is the lamp"), zellige: qsTr("Tiles from Fez"), cartouche: qsTr("A handheld console"),
        windows: qsTr("Fluent, with a side column"), tahoe: qsTr("Floating glass"), depenses: qsTr("Its design system, to the letter"), ligne: qsTr("Every page is a station"),
        synthe: qsTr("Keys and faders"), orbite: qsTr("Every page is a planet"), glass: qsTr("The desktop shows through"), starfall: qsTr("A night sky")
    })
    function themeName(id) { return names[id] || id }
    readonly property var partNames: ({ colors: qsTr("Colors"), frame: qsTr("Frame"), nav: qsTr("Navigation"), cards: qsTr("Cards and buttons"), backdrop: qsTr("Backdrop"), text: qsTr("Fonts"), lumo: qsTr("Lumo"), motion: qsTr("Motion") })
    readonly property var colorNames: ({
        bg: qsTr("Background"), bg2: qsTr("Background, lower down"), card: qsTr("Cards"), control: qsTr("Buttons"), line: qsTr("Lines"), text: qsTr("Text"), dim: qsTr("Quiet text"),
        accent: qsTr("Accent"), good: qsTr("Success"), warn: qsTr("Needs you"), bad: qsTr("Error"), info: qsTr("At work"), shell: qsTr("Shell"),
        tone0: qsTr("Card: at work"), tone1: qsTr("Card: done"), tone2: qsTr("Card: needs you"), tone3: qsTr("Card: error"), tone4: qsTr("Card: resting")
    })
    readonly property var choiceNames: ({
        frame: { notch: qsTr("Notch"), panel: qsTr("Floating panel"), mosaic: qsTr("Mosaic"), console: qsTr("Console") },
        nav: { rail: qsTr("Rail"), words: qsTr("Words"), stars: qsTr("Stars"), tabs: qsTr("Tabs"), side: qsTr("Side column"), dock: qsTr("Dock"), line: qsTr("Metro"), keys: qsTr("Keys"), orbit: qsTr("Orbit") },
        buttons: { round: qsTr("Round"), soft: qsTr("Soft"), square: qsTr("Square") },
        level: { bar: qsTr("Bar"), knob: qsTr("Knob"), diamonds: qsTr("Diamonds"), blocks: qsTr("Blocks"), stations: qsTr("Stations"), fader: qsTr("Fader") },
        pattern: { none: qsTr("None"), light: qsTr("Lamp"), stars: qsTr("Stars"), zellige: qsTr("Zellige"), screen: qsTr("Screen"), dots: qsTr("Dots"), grid: qsTr("Grid"), network: qsTr("Metro map"), orbits: qsTr("Orbits"), waves: qsTr("Waves") },
        motion: { still: qsTr("Still"), calm: qsTr("Calm"), spring: qsTr("Springy"), bouncy: qsTr("Bouncy") },
        accentSource: { theme: qsTr("The theme's"), claude: "Claude", kde: shell.windows ? qsTr("Windows accent") : qsTr("KDE accent"), wallpaper: qsTr("Wallpaper"), album: qsTr("Album art"), custom: qsTr("Mine") }
    })

    // ------------------------------------------------------------ building blocks
    // A setting of the draft; once changed, an arrow gives the theme's own back.
    component Choice: SetRow {
        id: choice
        property string key
        IconButton {
            visible: page.isChanged(choice.key)
            size: 24; iconSize: 13; filled: false
            icon: Ui.icons.restart; tip: qsTr("As the theme had it")
            onClicked: page.reset(choice.key)
        }
    }
    component Chips: SetRow {
        id: chips
        property string key
        wide: true
        Flow {
            Layout.fillWidth: true
            spacing: 6
            Repeater {
                model: Themes.options[chips.key]
                PillButton {
                    required property string modelData
                    text: page.choiceNames[chips.key][modelData]
                    checked: page.spec[chips.key] === modelData
                    tint: Ui.accent
                    onClicked: page.set(chips.key, modelData)
                }
            }
            IconButton {
                visible: page.isChanged(chips.key)
                size: 28; iconSize: 13; filled: false
                icon: Ui.icons.restart; tip: qsTr("As the theme had it")
                onClicked: page.reset(chips.key)
            }
        }
    }
    component Amount: Choice {
        id: amount
        property real step: 1
        property string unit: " px"
        property real shown: 1      // what the number is multiplied by to be read
        Text { text: Math.round(page.spec[amount.key] * amount.shown) + amount.unit; color: Ui.dim; font.pixelSize: Ui.small + 1; horizontalAlignment: Text.AlignRight; Layout.preferredWidth: 48 }
        Slider {
            id: slider
            implicitWidth: 170; implicitHeight: 24
            from: Themes.ranges[amount.key][0]; to: Themes.ranges[amount.key][1]; stepSize: amount.step
            value: page.spec[amount.key]
            onMoved: page.set(amount.key, Math.round(value * 100) / 100)
            Accessible.name: amount.title
            background: Rectangle {
                x: slider.leftPadding; y: slider.topPadding + slider.availableHeight / 2 - 2
                width: slider.availableWidth; height: 4; radius: 2; color: Ui.track
                Rectangle { width: slider.visualPosition * parent.width; height: 4; radius: 2; color: Ui.accent }
            }
            handle: Rectangle {
                x: slider.leftPadding + slider.visualPosition * (slider.availableWidth - width)
                y: slider.topPadding + slider.availableHeight / 2 - 8
                width: 16; height: 16; radius: 8; color: "white"; border.width: slider.pressed ? 4 : 1; border.color: slider.pressed ? Ui.soft(Ui.accent, 0.6) : Ui.line
            }
        }
    }
    component FontPick: Choice {
        id: fontPick
        Pick {
            implicitWidth: 220
            choices: [{ id: "", label: fontPick.key === "font" ? qsTr("The computer's own") : fontPick.key === "mono" ? qsTr("The usual one") : qsTr("Like the text") }]
                     .concat(Themes.fonts.filter(f => f).map(f => ({ id: f, label: f })), page.otherFonts)
            value: page.spec[fontPick.key]
            onChosen: (v) => page.set(fontPick.key, v)
        }
    }
    readonly property var otherFonts: looks.families.filter(f => Themes.fonts.indexOf(f) < 0).map(f => ({ id: f, label: f }))
    component Thumb: Item {
        id: thumb
        property var look
        property string name
        property string hint
        property bool chosen
        property bool deletable: false
        signal picked()
        signal removed()
        implicitWidth: 150; implicitHeight: 142
        Accessible.role: Accessible.Button
        Accessible.name: name
        Accessible.onPressAction: picked()
        activeFocusOnTab: true
        Keys.onReturnPressed: picked()
        Keys.onSpacePressed: picked()
        LookThumb {
            id: mini
            anchors.fill: parent; anchors.bottomMargin: 38; anchors.margins: 3
            spec: Themes.resolve(thumb.look, page.dark)
            scale: thumbTap.pressed ? 0.97 : 1
        }
        Rectangle {
            anchors.fill: mini; anchors.margins: -3
            radius: 6; color: "transparent"
            border.width: thumb.chosen || thumb.activeFocus ? 2 : 1
            border.color: thumb.activeFocus ? Ui.info : thumb.chosen ? Ui.accent : thumbHover.hovered ? Ui.faint : Ui.line
        }
        Text { id: thumbName; anchors.top: mini.bottom; anchors.topMargin: 8; x: 3; width: parent.width - 6; text: thumb.name; color: thumb.chosen ? Ui.accent : Ui.text; font.pixelSize: Ui.small + 1; font.weight: Font.DemiBold; elide: Text.ElideRight }
        Text { anchors.top: thumbName.bottom; x: 3; width: parent.width - 6; text: thumb.hint; color: Ui.dim; font.pixelSize: Ui.px(10); elide: Text.ElideRight }
        HoverHandler { id: thumbHover; cursorShape: Qt.PointingHandCursor }
        TapHandler { id: thumbTap; onTapped: thumb.picked() }
        IconButton {
            visible: thumb.deletable && (thumbHover.hovered || activeFocus)
            anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 4
            size: 24; iconSize: 12; icon: Ui.icons.trash; tint: Ui.bad; tip: qsTr("Delete")
            onClicked: thumb.removed()
        }
    }
    component Grid_: GridLayout {
        Layout.fillWidth: true
        columns: Math.max(2, Math.floor((width + 12) / 156))
        columnSpacing: 12; rowSpacing: 14
        uniformCellWidths: false
    }

    // ------------------------------------------------------------ layout
    readonly property bool wide: width >= 860

    // the preview: always in sight, beside the choices or above them
    ColumnLayout {
        id: stage
        x: page.wide ? page.width - width - 24 : 24
        y: 20
        width: page.wide ? Math.min(560, page.width * 0.48) : page.width - 48
        height: page.wide ? page.height - 40 : 344
        spacing: 10

        LookPreview {
            id: preview
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.maximumHeight: page.wide ? width * 0.95 : 10000
            readonly property var seen: compare.down ? page.wornSpec : page.spec
            spec: JSON.stringify(seen)
            accent: page.accentOf(seen)
            scene: page.scene
            picture: page.backdrop === "wallpaper" ? looks.wallpaper() : ""
            clothes: Ui.headFor(shell.head, false) + "," + Ui.outfitChoice(shell.outfit)
            onPicked: (scene) => page.scene = scene
            Rectangle { z: 5; anchors.fill: parent; anchors.margins: -1; color: "transparent"; radius: 2; border.width: 1; border.color: Ui.line }
        }
        Flow {
            Layout.fillWidth: true
            spacing: 6
            Repeater {
                model: [{ id: "agents", label: qsTr("Sessions") }, { id: "request", label: qsTr("Request") }, { id: "music", label: qsTr("Music") }, { id: "controls", label: qsTr("Controls") }, { id: "pill", label: qsTr("Pill") }, { id: "settings", label: qsTr("Settings") }]
                PillButton { required property var modelData; implicitHeight: 26; text: modelData.label; checked: page.scene === modelData.id; tint: Ui.accent; onClicked: page.scene = modelData.id }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            IconButton { icon: page.dark ? Ui.icons.moon : Ui.icons.sun; tip: page.dark ? qsTr("See its light version") : qsTr("See its dark version"); onClicked: page.dark = !page.dark }
            IconButton { icon: Ui.icons.camera; active: page.backdrop === "wallpaper"; tip: qsTr("On my wallpaper"); onClicked: page.backdrop = page.backdrop === "wallpaper" ? "plain" : "wallpaper" }
            IconButton { icon: Ui.icons.restart; rotation: 0; tip: qsTr("Undo"); opacity: page.past.length ? 1 : 0.4; onClicked: page.undo() }
            IconButton { icon: Ui.icons.history; tip: qsTr("Redo"); opacity: page.future.length ? 1 : 0.4; onClicked: page.redo(); transform: Scale { origin.x: 15; xScale: -1 } }
            PillButton { id: compare; implicitHeight: 30; text: qsTr("Before"); enabledLook: page.dirty; Tip { target: compare; shown: compareHover.hovered; above: true; text: qsTr("Hold to see the theme Lumo wears now") } HoverHandler { id: compareHover } }
            Item { Layout.fillWidth: true }
            PillButton { visible: page.dirty; implicitHeight: 32; text: qsTr("Cancel"); onClicked: page.wear(page.worn) }
            PillButton { implicitHeight: 32; primary: true; tint: Ui.accent; text: page.dirty ? qsTr("Apply") : qsTr("Applied"); enabledLook: page.dirty; onClicked: page.apply() }
        }
        Text { visible: page.said.length > 0; Layout.fillWidth: true; text: page.said; color: Ui.accent; font.pixelSize: Ui.small + 1; wrapMode: Text.Wrap }
        Item { visible: page.wide; Layout.fillHeight: true; Layout.preferredHeight: 0 }
    }
    Shortcut { sequences: [StandardKey.Undo]; enabled: page.visible; onActivated: page.undo() }
    Shortcut { sequences: [StandardKey.Redo]; enabled: page.visible; onActivated: page.redo() }

    // Settings' search opened one of its rows.
    function reveal(row) {
        flick.contentY = Math.max(0, Math.min(row.mapToItem(col, 0, 0).y - 60, flick.contentHeight - flick.height))
        row.flash()
    }
    readonly property alias rows: col

    Flickable {
        id: flick
        x: 0
        y: page.wide ? 0 : stage.y + stage.height + 10
        width: page.wide ? stage.x : page.width
        height: page.height - y
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        contentHeight: col.implicitHeight + 60
        ScrollBar.vertical: ScrollBar { policy: flick.contentHeight > flick.height ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff }

        ColumnLayout {
            id: col
            x: 24; y: page.wide ? 28 : 12
            width: flick.width - 48
            spacing: 24

            ColumnLayout {
                spacing: 4
                Text { text: qsTr("Themes"); color: Ui.text; font.pixelSize: Ui.px(26); font.weight: Font.Bold; font.family: Ui.headFont }
                Text { Layout.fillWidth: true; text: qsTr("Try anything: the preview follows every choice. Lumo changes when you apply it."); color: Ui.dim; font.pixelSize: Ui.body; wrapMode: Text.Wrap }
            }

            // ------------------------------------------------ light or dark
            SetGroup {
                title: qsTr("Light or dark")
                footer: looks.mode === "system" ? (shell.windows ? qsTr("When Windows changes, Lumo changes with it, by itself.") : qsTr("When your desktop changes, Lumo changes with it, by itself."))
                                                : qsTr("Every theme has both versions; this is the one they all show.")
                SetRow {
                    title: qsTr("Version of every theme")
                    description: qsTr("Applied right away.")
                    wide: true
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        Repeater {
                            model: [{ id: "system", icon: Ui.icons.gear, label: qsTr("System") }, { id: "light", icon: Ui.icons.sun, label: qsTr("Light") }, { id: "dark", icon: Ui.icons.moon, label: qsTr("Dark") }]
                            Rectangle {
                                id: mode
                                required property var modelData
                                readonly property bool on: looks.mode === modelData.id
                                Layout.fillWidth: true
                                implicitHeight: 58; radius: Ui.r(10)
                                color: on ? Ui.soft(Ui.accent, 0.18) : modeHover.hovered ? Ui.controlHover : Ui.control
                                border.width: on || activeFocus ? 2 : 0; border.color: activeFocus ? Ui.info : Ui.accent
                                activeFocusOnTab: true
                                Accessible.role: Accessible.RadioButton; Accessible.name: modelData.label; Accessible.checked: on
                                Keys.onSpacePressed: choose()
                                function choose() { looks.mode = modelData.id; page.dark = looks.dark }
                                Column {
                                    anchors.centerIn: parent; spacing: 5
                                    Icon { anchors.horizontalCenter: parent.horizontalCenter; path: mode.modelData.icon; size: 18; tint: mode.on ? Ui.accent : Ui.dim }
                                    Text { text: mode.modelData.label; color: Ui.text; font.pixelSize: Ui.small + 1; font.weight: mode.on ? Font.DemiBold : Font.Medium }
                                }
                                HoverHandler { id: modeHover; cursorShape: Qt.PointingHandCursor }
                                TapHandler { onTapped: mode.choose() }
                            }
                        }
                    }
                }
            }

            // ------------------------------------------------ the gallery
            ColumnLayout {
                readonly property bool isGroup: true
                readonly property string title: qsTr("Themes")
                Layout.fillWidth: true
                spacing: 12
                RowLayout {
                    Layout.fillWidth: true
                    Text { Layout.fillWidth: true; Layout.leftMargin: 4; text: qsTr("Pick a theme").toUpperCase(); color: Ui.dim; font.pixelSize: Ui.px(11); font.weight: Font.DemiBold; font.letterSpacing: 0.9 }
                    PillButton { text: qsTr("Surprise me"); implicitHeight: 28; onClicked: page.wear(Themes.surprise(page.draft, page.locked)) }
                }
                Grid_ {
                    Repeater {
                        model: Themes.presets.map(p => p.id)
                        Thumb {
                            required property string modelData
                            Layout.fillWidth: true
                            look: ({ base: modelData }); name: page.themeName(modelData); hint: page.hints[modelData]
                            chosen: page.own < 0 && page.draft.base === modelData
                            onPicked: page.wear({ base: modelData })
                        }
                    }
                }
                Text { visible: page.mine.length > 0; Layout.leftMargin: 4; Layout.topMargin: 8; text: qsTr("Yours").toUpperCase(); color: Ui.dim; font.pixelSize: Ui.px(11); font.weight: Font.DemiBold; font.letterSpacing: 0.9 }
                Grid_ {
                    visible: page.mine.length > 0
                    Repeater {
                        model: page.mine
                        Thumb {
                            required property var modelData
                            required property int index
                            Layout.fillWidth: true
                            look: modelData; name: modelData.name || page.themeName(modelData.base); hint: qsTr("From %1").arg(page.themeName(modelData.base))
                            chosen: page.own === index
                            deletable: true
                            onPicked: page.wear(modelData, index)
                            onRemoved: page.remove(index)
                        }
                    }
                    Item { visible: page.mine.length < 3; Layout.fillWidth: true; Layout.columnSpan: 1; implicitWidth: 150; implicitHeight: 1 }
                    Item { visible: page.mine.length < 2; Layout.fillWidth: true; implicitWidth: 150; implicitHeight: 1 }
                }
            }

            // ------------------------------------------------ save
            SetGroup {
                title: qsTr("Your theme")
                footer: qsTr("A code is a line of text: send it to anyone who has Lumo, they paste it here.")
                SetRow {
                    title: page.own >= 0 ? qsTr("Name") : qsTr("Save as a theme of mine")
                    description: page.own >= 0 ? qsTr("Your changes stay in the preview until you update it.") : page.customized ? qsTr("%1 choices changed from %2.").arg(Themes.changed(page.draft)).arg(page.themeName(page.draft.base)) : qsTr("Change anything below, then keep your mix under its own name.")
                    wide: true
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        Field {
                            id: nameField
                            Layout.fillWidth: true
                            multiline: false
                            placeholder: page.suggestedName()
                            text: page.own >= 0 ? page.draft.name : ""
                            onAccepted: page.own >= 0 ? page.rename(text) : page.save(text.trim())
                        }
                        PillButton { visible: page.own >= 0; text: qsTr("Rename"); implicitHeight: 32; enabledLook: nameField.text.trim().length > 0 && nameField.text !== page.draft.name; onClicked: page.rename(nameField.text) }
                        PillButton { visible: page.own >= 0; text: qsTr("Update"); implicitHeight: 32; primary: true; tint: Ui.accent; enabledLook: page.own >= 0 && JSON.stringify(page.mine[page.own]) !== JSON.stringify(page.draft); onClicked: page.update() }
                        PillButton { text: page.own >= 0 ? qsTr("Duplicate") : qsTr("Save"); implicitHeight: 32; primary: page.own < 0; tint: Ui.accent; onClicked: page.save(page.own >= 0 ? "" : nameField.text.trim()) }
                    }
                }
                SetRow {
                    title: qsTr("Share")
                    wide: true
                    Flow {
                        Layout.fillWidth: true
                        spacing: 6
                        PillButton { text: qsTr("Copy its code"); onClicked: { looks.copy(page.code()); page.note(qsTr("Its code is copied.")) } }
                        PillButton { text: qsTr("Paste a code"); onClicked: page.read(looks.pasted()) }
                        PillButton { text: qsTr("Save to a file"); onClicked: exportFile.open() }
                        PillButton { text: qsTr("Open a file"); onClicked: importFile.open() }
                        PillButton { visible: page.customized; text: qsTr("Undo every change"); textColor: Ui.bad; onClicked: page.wear({ base: page.draft.base }) }
                    }
                }
            }

            // ------------------------------------------------ mix
            SetGroup {
                title: qsTr("Mix the themes")
                footer: qsTr("Each part from the theme you like. A locked part doesn't move when you ask for a surprise.")
                Repeater {
                    model: Themes.parts.map(p => p.id)
                    SetRow {
                        id: part
                        required property string modelData
                        readonly property string from: Themes.sourceOf(page.draft, modelData)
                        title: page.partNames[modelData]
                        Pick {
                            implicitWidth: 180
                            choices: (part.from ? [] : [{ id: "", label: qsTr("My choices") }]).concat(Themes.presets.map(p => ({ id: p.id, label: page.themeName(p.id) })))
                            value: part.from
                            onChosen: (id) => { if (id) page.put(Themes.take(page.draft, part.modelData, { base: id })) }
                        }
                        IconButton {
                            readonly property bool on: page.locked.indexOf(part.modelData) >= 0
                            icon: Ui.icons.lock; active: on; tint: Ui.faint; tip: on ? qsTr("Locked") : qsTr("Lock it")
                            onClicked: page.locked = on ? page.locked.filter(p => p !== part.modelData) : page.locked.concat([part.modelData])
                        }
                    }
                }
            }

            // ------------------------------------------------ colors
            SetGroup {
                title: page.dark ? qsTr("Colors, dark version") : qsTr("Colors, light version")
                footer: qsTr("The dark and the light versions each keep their own colors.")
                SetRow {
                    visible: ways.count > 0
                    title: qsTr("Other colors for this theme")
                    wide: true
                    Flow {
                        Layout.fillWidth: true
                        spacing: 6
                        PillButton { text: qsTr("Its own"); onClicked: page.put(Themes.take(page.draft, "colors", { base: page.draft.base })) }
                        Repeater {
                            id: ways
                            model: Themes.preset(page.draft.base).ways
                            PillButton {
                                id: way
                                required property var modelData
                                text: "     " + page.themeName(modelData.id)
                                checked: page.spec.accent === (page.dark ? modelData.dark : modelData.light).accent
                                tint: Ui.accent
                                Rectangle { x: 10; anchors.verticalCenter: parent.verticalCenter; width: 14; height: 14; radius: 7; color: (page.dark ? way.modelData.dark : way.modelData.light).accent; border.width: 1; border.color: Ui.line }
                                onClicked: {
                                    let l = Themes.take(page.draft, "colors", { base: page.draft.base })
                                    l = Themes.change(l, modelData.dark, true)
                                    page.put(Themes.change(l, modelData.light, false))
                                }
                            }
                        }
                    }
                }
                SetRow {
                    title: qsTr("A whole palette from one color")
                    description: qsTr("Dark and light, made to be read.")
                    wide: true
                    Flow {
                        Layout.fillWidth: true
                        spacing: 6
                        PillButton { text: qsTr("From my wallpaper"); onClicked: page.dress(looks.colorOf("")) }
                        PillButton { text: qsTr("From a picture"); onClicked: pictureFile.open() }
                        PillButton { text: qsTr("From the accent"); onClicked: page.dress(page.accentOf(page.spec)) }
                        PillButton { text: qsTr("From the screen"); onClicked: { page.picking = "palette"; tools.pickColor() } }
                    }
                }
                Chips { key: "accentSource"; title: qsTr("Accent"); description: qsTr("Where the color of buttons and sliders comes from. The album's follows the music.") }
                SetRow {
                    title: qsTr("Every color")
                    description: qsTr("Pick one to change it.")
                    wide: true
                    Flow {
                        Layout.fillWidth: true
                        spacing: 8
                        Repeater {
                            model: Themes.colorKeys.filter(k => k !== "tones").concat(page.spec.toned ? ["tone0", "tone1", "tone2", "tone3", "tone4"] : [])
                            Rectangle {
                                id: swatch
                                required property string modelData
                                readonly property string value: page.colorOf(modelData)
                                readonly property bool on: editor.key === modelData
                                width: 34; height: 34; radius: Ui.r(9)
                                color: Themes.over(value, String(page.spec.bg))
                                border.width: on || activeFocus ? 3 : 1
                                border.color: activeFocus ? Ui.info : on ? Ui.accent : Ui.faint
                                activeFocusOnTab: true
                                Accessible.role: Accessible.Button; Accessible.name: page.colorNames[modelData]
                                Keys.onSpacePressed: editor.pick(modelData)
                                Rectangle { visible: page.weak.some(c => c.key === swatch.modelData); anchors.right: parent.right; anchors.top: parent.top; anchors.margins: -3; width: 11; height: 11; radius: 5.5; color: Ui.warn; border.width: 1; border.color: Ui.ground }
                                HoverHandler { id: swatchHover; cursorShape: Qt.PointingHandCursor }
                                TapHandler { onTapped: editor.pick(swatch.modelData) }
                                Tip { target: swatch; shown: swatchHover.hovered; above: true; text: page.colorNames[swatch.modelData] }
                            }
                        }
                    }
                    ColumnLayout {
                        id: editor
                        property string key: "accent"
                        // hue, saturation and value, kept while a grey forgets them
                        property real h: 0
                        property real s: 0
                        property real v: 0
                        function pick(k) { key = k; load() }
                        function load() { const c = Qt.color(page.colorOf(key)); if (c.hsvHue >= 0) h = c.hsvHue; s = c.hsvSaturation; v = c.hsvValue }
                        function give() { page.paint(key, Ui.hex(Qt.hsva(h, s, v, 1))) }
                        Component.onCompleted: load()
                        Connections { target: page; function onSpecChanged() { if (!area.pressed && !hueArea.pressed) editor.load() } }
                        Layout.fillWidth: true
                        spacing: 8
                        RowLayout {
                            Layout.fillWidth: true
                            Text { Layout.fillWidth: true; text: page.colorNames[editor.key]; color: Ui.text; font.pixelSize: Ui.body; font.weight: Font.DemiBold; elide: Text.ElideRight }
                            IconButton { size: 26; iconSize: 14; icon: Ui.icons.picker; tip: qsTr("Take it from the screen"); onClicked: { page.picking = editor.key; tools.pickColor() } }
                            IconButton { visible: page.isChanged(editor.key.indexOf("tone") === 0 ? "tones" : editor.key); size: 26; iconSize: 13; icon: Ui.icons.restart; tip: qsTr("As the theme had it"); onClicked: page.reset(editor.key.indexOf("tone") === 0 ? "tones" : editor.key) }
                            Field {
                                implicitWidth: 104; multiline: false; mono: true
                                text: Ui.hex(Qt.color(page.colorOf(editor.key)))
                                onAccepted: if (Themes.isColor(text.trim())) page.paint(editor.key, text.trim().toUpperCase())
                            }
                        }
                        Rectangle {   // saturation across, value down
                            Layout.fillWidth: true
                            implicitHeight: 120
                            color: Qt.hsva(editor.h, 1, 1, 1)
                            Rectangle { anchors.fill: parent; gradient: Gradient { orientation: Gradient.Horizontal; GradientStop { position: 0; color: "#FFFFFFFF" } GradientStop { position: 1; color: "#00FFFFFF" } } }
                            Rectangle { anchors.fill: parent; gradient: Gradient { GradientStop { position: 0; color: "#00000000" } GradientStop { position: 1; color: "#FF000000" } } }
                            Rectangle { x: editor.s * parent.width - 8; y: (1 - editor.v) * parent.height - 8; width: 16; height: 16; radius: 8; color: "transparent"; border.width: 2; border.color: editor.v > 0.6 && editor.s < 0.5 ? "black" : "white" }
                            MouseArea {
                                id: area
                                anchors.fill: parent
                                preventStealing: true
                                function at(m) { editor.s = Math.max(0, Math.min(1, m.x / width)); editor.v = 1 - Math.max(0, Math.min(1, m.y / height)); editor.give() }
                                onPressed: (m) => at(m)
                                onPositionChanged: (m) => at(m)
                            }
                        }
                        Rectangle {   // hue
                            Layout.fillWidth: true
                            implicitHeight: 16; radius: 8
                            gradient: Gradient {
                                orientation: Gradient.Horizontal
                                GradientStop { position: 0; color: "#FF0000" } GradientStop { position: 0.167; color: "#FFFF00" } GradientStop { position: 0.333; color: "#00FF00" }
                                GradientStop { position: 0.5; color: "#00FFFF" } GradientStop { position: 0.667; color: "#0000FF" } GradientStop { position: 0.833; color: "#FF00FF" } GradientStop { position: 1; color: "#FF0000" }
                            }
                            Rectangle { x: editor.h * (parent.width - 16); width: 16; height: 16; radius: 8; color: Qt.hsva(editor.h, 1, 1, 1); border.width: 2; border.color: "white" }
                            MouseArea {
                                id: hueArea
                                anchors.fill: parent
                                preventStealing: true
                                function at(m) { editor.h = Math.max(0, Math.min(0.999, m.x / width)); editor.give() }
                                onPressed: (m) => at(m)
                                onPositionChanged: (m) => at(m)
                            }
                        }
                    }
                }
                SetRow {
                    title: page.weak.length ? qsTr("Some of it is hard to read") : qsTr("Everything reads well")
                    description: page.weak.length ? page.weakWords() : qsTr("Every text stands out enough from what is behind it.")
                    Icon { visible: page.weak.length === 0; path: Ui.icons.check; size: 18; tint: Ui.good }
                    PillButton { visible: page.weak.length > 0; text: qsTr("Fix it"); primary: true; tint: Ui.accent; onClicked: page.setAll(Themes.fixContrast(page.spec)) }
                }
                Choice { key: "toned"; title: qsTr("Cards take the color of their state"); description: qsTr("At work, done, needs you…"); Toggle { on: page.spec.toned; onToggled: (v) => page.set("toned", v) } }
            }

            // ------------------------------------------------ shapes
            SetGroup {
                title: qsTr("Shapes")
                Chips { key: "frame"; title: qsTr("Frame") }
                Chips { key: "nav"; title: qsTr("Navigation"); description: qsTr("How the island shows its pages.") }
                Chips { key: "buttons"; title: qsTr("Buttons") }
                Chips { key: "level"; title: qsTr("Sliders") }
                Amount { visible: page.spec.frame !== "mosaic"; key: "frameRadius"; title: qsTr("Corners of the island") }
                Amount { key: "radius"; title: qsTr("Corners of the cards") }
                Amount { key: "gap"; title: qsTr("Room between cards") }
                Amount { visible: page.spec.frame === "notch" || page.spec.frame === "panel"; key: "border"; title: qsTr("Edge of the island") }
                Amount { key: "outline"; title: qsTr("Edge of the cards") }
                Amount { key: "islandWidth"; step: 10; title: qsTr("Width of the island") }
                Amount { key: "pillHeight"; title: qsTr("Height of the pill") }
            }

            // ------------------------------------------------ backdrop
            SetGroup {
                title: qsTr("Backdrop")
                Chips { key: "pattern"; title: qsTr("Pattern") }
                Amount { visible: page.spec.pattern !== "none"; key: "patternStrength"; step: 0.05; shown: 100; unit: " %"; title: qsTr("Strength") }
                Choice { key: "seeThrough"; title: qsTr("Glass"); description: qsTr("The desktop shows through the island, blurred."); Toggle { on: page.spec.seeThrough; onToggled: (v) => page.setAll(v && page.spec.opacity > 0.9 ? { seeThrough: true, opacity: 0.7 } : { seeThrough: v }) } }
                Amount { key: "opacity"; step: 0.05; shown: 100; unit: " %"; title: qsTr("Opacity") }
            }

            // ------------------------------------------------ text
            SetGroup {
                title: qsTr("Text")
                FontPick { key: "font"; title: qsTr("Text font") }
                FontPick { key: "headFont"; title: qsTr("Title font") }
                FontPick { key: "mono"; title: qsTr("Code font") }
                Amount { key: "textScale"; step: 0.05; shown: 100; unit: " %"; title: qsTr("Size") }
            }

            // ------------------------------------------------ Lumo
            SetGroup {
                title: qsTr("Lumo and motion")
                Choice {
                    key: "lumoColor"
                    title: qsTr("Lumo's color")
                    description: page.spec.lumoColor ? qsTr("Its own.") : qsTr("Follows the accent.")
                    wide: true
                    Flow {
                        Layout.fillWidth: true
                        spacing: 8
                        Repeater {
                            model: ["", "#D97757", "#7AA2F7", "#4FD1C5", "#B48CFF", "#FF8FB1", "#F5C451", "#3DD68C", "#E5E7EF"]
                            Mascot {
                                id: tinted
                                required property string modelData
                                size: 34; alive: false; enabled: true
                                color: modelData || page.accentOf(page.spec)
                                onPoked: page.set("lumoColor", modelData)
                                Rectangle { visible: String(page.spec.lumoColor).toUpperCase() === tinted.modelData; anchors.horizontalCenter: parent.horizontalCenter; y: 40; width: 6; height: 6; radius: 3; color: Ui.accent }
                            }
                        }
                    }
                }
                Chips { key: "motion"; title: qsTr("How the island moves") }
                SetRow {
                    title: qsTr("Reduce motion")
                    description: qsTr("Calms every animation: no dancing, no bursts of light, no flips.")
                    Toggle { on: prefs.reduceMotion; onToggled: (v) => prefs.reduceMotion = v }
                }
            }
        }
    }

    property var locked: []
    property string picking: ""
    Connections {
        target: tools
        function onColorPicked(hex) {
            if (page.picking === "palette") page.dress(hex); else if (page.picking) page.paint(page.picking, hex)
            page.picking = ""
        }
    }
    function colorOf(key) { return key.indexOf("tone") === 0 ? String(spec.tones[Number(key.slice(4))]) : key === "accent" ? Ui.hex(accentOf(spec)) : String(spec[key]) }
    function paint(key, hex) {
        if (key.indexOf("tone") === 0) { const t = spec.tones.slice(); t[Number(key.slice(4))] = hex; put(Themes.change(draft, { tones: t }, dark), key) }
        else put(Themes.change(draft, key === "accent" ? { accent: hex, accentSource: "theme" } : { [key]: hex }, dark), key)
    }
    function weakWords() {
        const seen = []
        for (const c of weak) { const n = colorNames[c.key]; if (seen.indexOf(n) < 0) seen.push(n) }
        return qsTr("Too close to what is behind: %1.").arg(seen.join(", ").toLowerCase())
    }

    FileDialog { id: exportFile; fileMode: FileDialog.SaveFile; defaultSuffix: "lumotheme"; nameFilters: [qsTr("Lumo theme (*.lumotheme)")]; onAccepted: page.note(looks.save(selectedFile, JSON.stringify(page.draft, null, 2)) ? qsTr("Saved.") : qsTr("It couldn't be saved there.")) }
    FileDialog { id: importFile; nameFilters: [qsTr("Lumo theme (*.lumotheme)")]; onAccepted: page.read(looks.open(selectedFile)) }
    FileDialog { id: pictureFile; nameFilters: [qsTr("Pictures (*.png *.jpg *.jpeg *.webp *.bmp)")]; onAccepted: page.dress(looks.colorOf(selectedFile)) }
}
