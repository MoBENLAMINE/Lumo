import QtQuick
import QtQuick.Window

// Windows' own title bar, in the theme's colours: put one in each window that
// has one. Elsewhere the desktop draws it, and this does nothing.
Item {
    id: bar
    property color ground: Ui.ground
    property color ink: Ui.text
    visible: false
    function paint() { if (Window.window && Window.window.visible) shell.paintTitleBar(Window.window, ground, ink) }
    onGroundChanged: Qt.callLater(paint)
    onInkChanged: Qt.callLater(paint)
    Connections {
        target: bar.Window.window
        // Windows (or Qt) sets it again when the window shows or the system's mode changes.
        function onVisibleChanged() { Qt.callLater(bar.paint) }
        function onActiveChanged() { Qt.callLater(bar.paint) }
    }
}
