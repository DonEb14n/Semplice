import QtQuick

// The mark of the track that is playing (in the place of its number): bars that move like a level meter while it
// plays and stand still while it is paused.
Item {
    id: root

    property bool running: true
    property color color: Theme.text
    readonly property var low: [0.35, 0.55, 0.3, 0.45]
    readonly property var high: [0.9, 0.7, 1.0, 0.8]
    readonly property var beat: [380, 290, 340, 430]     // ms; unequal, so the bars never march together

    implicitWidth: Theme.px(18)
    implicitHeight: Theme.px(16)

    Row {
        anchors.bottom: parent.bottom
        height: parent.height
        spacing: Math.max(1, Math.round(root.width / 14))
        Repeater {
            model: 4
            delegate: Rectangle {
                id: bar
                required property int index
                property real level: root.low[index]
                width: Math.max(2, Math.floor((root.width - parent.spacing * 3) / 4))
                height: Math.max(2, Math.round(root.height * level))
                anchors.bottom: parent.bottom
                radius: width / 3
                color: root.color
                SequentialAnimation on level {
                    running: root.visible
                    paused: !root.running
                    loops: Animation.Infinite
                    NumberAnimation { to: root.high[bar.index]; duration: root.beat[bar.index]; easing.type: Easing.InOutSine }
                    NumberAnimation { to: root.low[bar.index]; duration: root.beat[bar.index]; easing.type: Easing.InOutSine }
                }
            }
        }
    }
}
