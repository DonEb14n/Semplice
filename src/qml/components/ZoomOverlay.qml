import QtQuick

// A cover or an artist's picture shown large over the window; whatever is behind it is blurred (Main.qml) and a click anywhere
// but on the picture closes it. The picture tilts in 3D towards the pointer, the way the cards of Steam do: the nearer the pointer
// is to an edge, the more that edge sinks.
Item {
    id: root

    property string source: ""
    property bool round: false
    readonly property bool shown: source.length > 0
    readonly property real progress: fade
    property real fade: shown ? 1 : 0
    Behavior on fade { NumberAnimation { duration: Theme.durationNormal * 1.4; easing.type: Easing.OutCubic } }
    signal closeRequested

    visible: fade > 0.001

    Rectangle {
        anchors.fill: parent
        color: Theme.veil
        opacity: 0.3 * root.fade
    }

    // the pointer: its place against the middle of the picture, from -1 (left / top edge) to 1 (right / bottom edge)
    property real pointerX: 0
    property real pointerY: 0
    readonly property real maxTilt: 14

    HoverHandler {
        id: hover
        enabled: root.shown
        onPointChanged: {
            const p = card.mapFromItem(root, point.position.x, point.position.y)
            root.pointerX = Math.max(-1, Math.min(1, (p.x - card.width / 2) / (card.width / 2)))
            root.pointerY = Math.max(-1, Math.min(1, (p.y - card.height / 2) / (card.height / 2)))
        }
        onHoveredChanged: if (!hovered) { root.pointerX = 0; root.pointerY = 0 }
    }
    TapHandler {
        enabled: root.shown
        onTapped: (point) => {
            const p = card.mapFromItem(root, point.position.x, point.position.y)
            if (p.x < 0 || p.y < 0 || p.x > card.width || p.y > card.height)
                root.closeRequested()
        }
    }

    Item {
        id: card
        width: Math.min(root.width, root.height) * 0.78
        height: width
        anchors.centerIn: parent
        opacity: root.fade
        scale: 0.86 + 0.14 * root.fade

        // the tilt follows the pointer softly
        property real tiltX: -root.pointerY * root.maxTilt     // the edge the pointer is near goes away from the viewer
        property real tiltY: root.pointerX * root.maxTilt
        Behavior on tiltX { NumberAnimation { duration: Theme.durationNormal; easing.type: Easing.OutCubic } }
        Behavior on tiltY { NumberAnimation { duration: Theme.durationNormal; easing.type: Easing.OutCubic } }
        transform: [
            Rotation { origin.x: card.width / 2; origin.y: card.height / 2; axis { x: 1; y: 0; z: 0 } angle: card.tiltX },
            Rotation { origin.x: card.width / 2; origin.y: card.height / 2; axis { x: 0; y: 1; z: 0 } angle: card.tiltY }
        ]

        Avatar {
            anchors.fill: parent
            source: root.source
            round: root.round
        }
    }
}
