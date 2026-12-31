import QtQuick

// Pick what Nilo wears, on its head and on its body. Resting on a tile lets you
// try it on (`tryingHead`, `tryingOutfit`: undefined when you don't).
// "Auto" puts the headphones on while music plays, so its tile wears them.
Column {
    id: wardrobe
    property string head: "auto"
    property string outfit: ""
    property var tryingHead
    property var tryingOutfit
    // One half at a time, with two tabs, where room is short.
    property bool tabs: false
    property string half: "head"
    property color mascotColor: Ui.nilo
    signal headPicked(string id)
    signal outfitPicked(string id)

    readonly property string wornHead: Ui.headChoice(head)
    readonly property string wornOutfit: Ui.outfitChoice(outfit)
    // The other half of the costume Nilo wears a half of; "" when it's whole.
    readonly property string rest: {
        const h = wornHead, o = wornOutfit
        if (half === "outfit" && o && o !== h && has(Ui.heads, o)) return o
        if (h && h !== o && has(Ui.outfits, h)) return h
        return o && o !== h && has(Ui.heads, o) ? o : ""
    }
    function has(list, id) { return list.some(x => x.id === id && missing(x) === 0) }
    function missing(piece) { stats.revision; return Math.max(0, (piece.needs || 0) - stats.finished()) }

    spacing: 10
    onVisibleChanged: if (!visible) { tryingHead = undefined; tryingOutfit = undefined }

    Row {
        visible: wardrobe.tabs
        spacing: 6
        PillButton { text: qsTr("Head"); implicitHeight: 28; checked: wardrobe.half === "head"; tint: Ui.accent; onClicked: wardrobe.half = "head" }
        PillButton { text: qsTr("Outfit"); implicitHeight: 28; checked: wardrobe.half === "outfit"; tint: Ui.accent; onClicked: wardrobe.half = "outfit" }
        PillButton { visible: wardrobe.rest !== ""; text: qsTr("Wear the whole costume"); implicitHeight: 28; onClicked: wardrobe.complete() }
    }

    function complete() {
        const id = rest
        if (wornHead !== id) headPicked(id)
        if (wornOutfit !== id) outfitPicked(id)
    }

    component Rail: Flow {
        id: rail
        property bool cap: true
        width: wardrobe.width
        spacing: 8
        readonly property int columns: Math.max(1, Math.floor((width + spacing) / (84 + spacing)))
        visible: !wardrobe.tabs || wardrobe.half === (cap ? "head" : "outfit")
        Repeater {
            model: rail.visible ? (rail.cap ? Ui.heads : Ui.outfits) : []
            Rectangle {
                id: tile
                required property var modelData
                readonly property int missing: wardrobe.missing(modelData)
                readonly property bool chosen: (rail.cap ? wardrobe.wornHead : wardrobe.wornOutfit) === modelData.id
                width: Math.floor((rail.width - (rail.columns - 1) * rail.spacing) / rail.columns); height: 96; radius: Ui.r(12)
                color: chosen ? Ui.soft(Ui.accent, 0.18) : tileHover.hovered ? Ui.cardHover : Ui.well
                border.width: chosen ? 1.5 : 1
                border.color: chosen ? Ui.accent : Ui.line
                scale: tileTap.pressed ? 0.95 : 1
                Behavior on scale { NumberAnimation { duration: 80 } }
                Behavior on color { ColorAnimation { duration: 120 } }

                Mascot {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: rail.cap ? 30 : 22
                    size: 38
                    color: wardrobe.mascotColor
                    alive: false
                    head: !rail.cap ? "" : tile.modelData.id === "auto" ? "headphones" : tile.modelData.id
                    outfit: rail.cap ? "" : tile.modelData.id
                    enabled: false
                    opacity: tile.missing ? 0.3 : 1
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 6
                    width: parent.width - 6
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                    text: tile.missing === 2 ? qsTr("in 2 sessions") : tile.missing ? qsTr("in %n sessions", "", tile.missing) : tile.modelData.label
                    color: tile.chosen ? Ui.text : Ui.dim
                    font.pixelSize: Ui.px(10)
                }
                HoverHandler {
                    id: tileHover
                    cursorShape: Qt.PointingHandCursor
                    onHoveredChanged: {
                        const key = rail.cap ? "tryingHead" : "tryingOutfit"
                        if (hovered) wardrobe[key] = tile.modelData.id
                        else if (wardrobe[key] === tile.modelData.id) wardrobe[key] = undefined
                    }
                }
                TapHandler {
                    id: tileTap
                    onTapped: if (!tile.missing) rail.cap ? wardrobe.headPicked(tile.modelData.id) : wardrobe.outfitPicked(tile.modelData.id)
                }
            }
        }
    }

    Text { visible: !wardrobe.tabs; text: qsTr("Head"); color: Ui.dim; font.pixelSize: Ui.small }
    Rail { cap: true }
    Text { visible: !wardrobe.tabs; text: qsTr("Outfit"); color: Ui.dim; font.pixelSize: Ui.small }
    Rail { cap: false }
    PillButton { visible: !wardrobe.tabs && wardrobe.rest !== ""; text: qsTr("Wear the whole costume"); implicitHeight: 30; onClicked: wardrobe.complete() }
}
