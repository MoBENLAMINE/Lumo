import QtQuick

// A slow, endless swell: `value` goes from 0 to 1 and back over `period`.
// Stepped, not animated: while any animation runs, Qt redraws every window at
// the screen's full rate, and these run for hours. Every Pulse ticks on the
// same marks of the clock, so several of them still make one frame.
Timer {
    id: pulse
    property int period: 2800
    property int step: 80
    property real value: 0
    property double since: 0
    repeat: true
    interval: step
    onRunningChanged: {
        since = Date.now()
        value = 0
    }
    onTriggered: {
        const now = Date.now(), left = step - now % step
        value = (1 - Math.cos(2 * Math.PI * ((now - since) % period) / period)) / 2
        interval = left < step / 4 ? left + step : left
    }
}
