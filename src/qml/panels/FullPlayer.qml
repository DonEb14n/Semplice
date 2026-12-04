import QtQuick
import QtQuick.Shapes

// The full-screen player (v1.1; it fills the window, not the screen): the cover at the bottom left, the previous / current / next tracks at the bottom right, the
// controls in a bar at the bottom, all over a slowly moving gradient made of the colours of the cover. The bar, the button
// that leaves the mode and the mouse pointer go away after a few quiet seconds and come back when the mouse moves.
Item {
    id: root

    required property var app
    readonly property var player: app.player
    readonly property var queue: app.queue
    readonly property var colors: app.palette.colors
    readonly property var lyrics: app.lyrics
    readonly property bool syncing: lyrics.syncing
    readonly property bool wordsVisible: syncing || (lyrics.available && lyrics.shown)
    onSyncingChanged: wake()

    // tap-to-sync: Space or Enter marks the beginning of the next line, Backspace takes the last mark back
    Shortcut { sequences: ["Space", "Return", "Enter"]; enabled: root.syncing; autoRepeat: false; onActivated: root.lyrics.mark() }
    Shortcut { sequence: "Backspace"; enabled: root.syncing; onActivated: root.lyrics.undoMark() }
    property bool controlsShown: true
    signal exitRequested

    readonly property real margin: Theme.space4 * 2
    readonly property real coverSize: Math.max(Theme.px(160), Math.min(height * 0.42, width * 0.28))
    // the room the bar takes: when it goes away the cover, the queue and the words move down into it
    property real barSpace: controlsShown ? bar.height : 0
    Behavior on barSpace { NumberAnimation { duration: Theme.durationNormal * 1.5; easing.type: Easing.OutCubic } }

    function wake() {
        controlsShown = true
        idle.restart()
    }

    Timer {
        id: idle
        interval: 3000
        running: true
        // an open popup, a pointer resting on the bar or a drag keeps the controls
        onTriggered: if (!root.syncing && root.app.popup === "" && !barHover.hovered && !slider.pressed && !volume.pressed) root.controlsShown = false
                     else restart()
    }
    Connections {
        target: root.player
        function onChanged() { root.app.palette.show(root.player.coverUrl) }
    }
    Component.onCompleted: {
        root.app.palette.show(root.player.coverUrl)
        root.lyrics.setActive(true)
    }
    Component.onDestruction: root.lyrics.setActive(false)

    // ---- background
    Rectangle {
        anchors.fill: parent
        color: root.colors[2]
        Behavior on color { ColorAnimation { duration: 900 } }
    }
    // a soft round spot of one colour that wanders slowly
    component Spot: Shape {
        id: spot
        property color tone
        property real fromX: 0
        property real toX: 0
        property real fromY: 0
        property real toY: 0
        property int period: 16000
        width: Math.max(root.width, root.height) * 1.1
        height: width
        Behavior on tone { ColorAnimation { duration: 900 } }
        SequentialAnimation on x {
            loops: Animation.Infinite
            NumberAnimation { from: spot.fromX; to: spot.toX; duration: spot.period; easing.type: Easing.InOutSine }
            NumberAnimation { from: spot.toX; to: spot.fromX; duration: spot.period; easing.type: Easing.InOutSine }
        }
        SequentialAnimation on y {
            loops: Animation.Infinite
            NumberAnimation { from: spot.fromY; to: spot.toY; duration: spot.period * 0.73; easing.type: Easing.InOutSine }
            NumberAnimation { from: spot.toY; to: spot.fromY; duration: spot.period * 0.73; easing.type: Easing.InOutSine }
        }
        ShapePath {
            strokeWidth: -1
            fillGradient: RadialGradient {
                centerX: spot.width / 2
                centerY: spot.height / 2
                focalX: centerX
                focalY: centerY
                centerRadius: spot.width / 2
                GradientStop { position: 0.0; color: spot.tone }
                GradientStop { position: 1.0; color: Qt.rgba(spot.tone.r, spot.tone.g, spot.tone.b, 0) }
            }
            PathRectangle { width: spot.width; height: spot.height }
        }
    }
    Item {
        anchors.fill: parent
        clip: true
        Spot { tone: root.colors[0]; fromX: -width * 0.55; toX: root.width * 0.25; fromY: -height * 0.55; toY: -height * 0.15; period: 17000 }
        Spot { tone: root.colors[1]; fromX: root.width - width * 0.45; toX: root.width * 0.1; fromY: root.height - height * 0.5; toY: -height * 0.35; period: 23000 }
        Spot { tone: root.colors[0]; fromX: root.width * 0.2; toX: root.width - width * 0.6; fromY: root.height - height * 0.35; toY: root.height * 0.15; period: 29000 }
    }

    // takes every click (nothing of the panels underneath reacts) and wakes the controls when the mouse moves
    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.AllButtons
        cursorShape: root.controlsShown ? Qt.ArrowCursor : Qt.BlankCursor
        onPositionChanged: root.wake()
        onPressed: root.wake()
        onDoubleClicked: if (!root.syncing) root.exitRequested()
        onWheel: (wheel) => wheel.accepted = true
    }

    Avatar {
        id: cover
        anchors { left: parent.left; leftMargin: root.margin; bottom: parent.bottom; bottomMargin: root.barSpace + root.margin }
        width: root.coverSize
        height: width
        round: false
        source: root.player.coverUrl
    }

    // ---- the words (from the tags of the file), between the cover and the queue: synced ones scroll along with the music and a
    // line can be clicked to jump there; plain ones are scrolled by hand
    ListView {
        id: words
        anchors {
            left: cover.right
            right: neighbours.left
            leftMargin: root.margin
            rightMargin: root.margin
            top: parent.top
            topMargin: root.margin + (root.syncing ? syncPanel.height + Theme.space3 : 0)
            bottom: cover.bottom
        }
        visible: opacity > 0
        opacity: root.wordsVisible ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: Theme.durationNormal * 2 } }
        clip: true
        spacing: Theme.space3
        boundsBehavior: Flickable.StopAtBounds
        model: root.lyrics.lines
        // the sung line sits a little above the middle; a scroll by hand holds the list until the next line
        currentIndex: root.syncing ? Math.max(root.lyrics.currentLine, 0) : root.lyrics.currentLine
        highlightFollowsCurrentItem: true
        highlightRangeMode: root.lyrics.synced || root.syncing ? ListView.ApplyRange : ListView.NoHighlightRange
        preferredHighlightBegin: height * 0.4
        preferredHighlightEnd: height * 0.4 + Theme.px(48)
        highlightMoveDuration: 450
        header: Item { height: root.lyrics.synced || root.syncing ? words.height * 0.4 : 0 }
        footer: Item { height: root.lyrics.synced || root.syncing ? words.height * 0.5 : 0 }
        onModelChanged: positionViewAtBeginning()
        delegate: Text {
            id: word
            required property string modelData
            required property int index
            // while timing it looks as it will when played: the bright line is the sung one, a tap moves on to the next
            readonly property bool sung: index === root.lyrics.currentLine
            readonly property bool upNext: root.syncing && index === root.lyrics.marked
            readonly property bool timed: root.syncing || root.lyrics.synced
            width: words.width
            text: modelData.length > 0 ? modelData : (root.lyrics.synced ? "\u266A" : " ")
            wrapMode: Text.WordWrap
            textFormat: Text.PlainText
            color: Theme.onImage
            opacity: !timed || sung ? 1 : upNext ? 0.65 : 0.42
            font.pixelSize: Math.round(Theme.fontDisplay * (timed ? 0.82 : 0.6))
            font.weight: Font.Bold
            style: Text.Raised
            styleColor: Theme.textShadow
            Behavior on opacity { NumberAnimation { duration: Theme.durationNormal } }
            HoverHandler { enabled: root.lyrics.synced; cursorShape: Qt.PointingHandCursor }
            TapHandler {
                enabled: root.lyrics.synced
                onTapped: root.player.seek(root.lyrics.timeOf(word.index))
            }
        }
    }

    // ---- tap-to-sync: what to do and the buttons, above the lines
    Column {
        id: syncPanel
        visible: root.syncing
        anchors { left: words.left; right: words.right; top: parent.top; topMargin: root.margin }
        spacing: Theme.space2
        Text {
            width: parent.width
            wrapMode: Text.WordWrap
            text: root.lyrics.saveFailed ? qsTr("The lyrics could not be saved. Try again.")
                                           : qsTr("Tap Space the moment the next line begins: the highlight moves to it. Backspace takes a tap back.")
            color: Theme.onImage
            font.pixelSize: Theme.fontBody
            style: Text.Raised
            styleColor: Theme.textShadow
        }
        Flow {
            width: parent.width
            spacing: Theme.space2
            PillButton { text: qsTr("Next line"); tint: Theme.onImage; active: !root.lyrics.saving && root.lyrics.marked < words.count; onClicked: root.lyrics.mark() }
            PillButton { text: qsTr("Undo"); tint: Theme.onImage; active: !root.lyrics.saving && root.lyrics.marked > 0; onClicked: root.lyrics.undoMark() }
            PillButton { text: qsTr("Start over"); tint: Theme.onImage; active: !root.lyrics.saving; onClicked: root.lyrics.restartSync() }
            PillButton { text: qsTr("Cancel"); tint: Theme.onImage; active: !root.lyrics.saving; onClicked: root.lyrics.cancelSync() }
            PillButton { text: qsTr("Save timing"); tint: Theme.onImage; active: root.lyrics.canSave; onClicked: root.lyrics.saveSync() }
        }
    }

    // ---- the previous, current and next track
    Column {
        id: neighbours
        anchors { right: parent.right; rightMargin: root.margin; bottom: cover.bottom }
        width: Math.min(Theme.px(380), root.width * 0.3)
        spacing: Theme.space2
        component Line: Rectangle {
            property alias cover: line.cover
            property alias title: line.title
            property alias artist: line.artist
            property bool current: false
            signal clicked
            width: neighbours.width - (current ? 0 : Theme.space4)
            height: line.implicitHeight + Theme.space1
            x: current ? 0 : Theme.space4
            radius: Theme.radiusControl
            color: Theme.surface
            opacity: current ? 1 : 0.78
            QueueRow {
                id: line
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width
                onClicked: parent.clicked()
            }
        }
        Line {
            visible: root.queue.hasPrevious
            cover: root.queue.previousCover
            title: root.queue.previousTitle
            artist: root.queue.previousArtist
            onClicked: root.queue.playPrevious()
        }
        Line {
            visible: root.queue.hasCurrent
            current: true
            cover: root.queue.currentCover
            title: root.queue.currentTitle
            artist: root.queue.currentArtist
        }
        Line {
            visible: root.queue.hasNext
            cover: root.queue.nextCover
            title: root.queue.nextTitle
            artist: root.queue.nextArtist
            onClicked: root.queue.playNext()
        }
    }

    // ---- words on / off (only when the track has some) and leaving the mode
    Rectangle {
        anchors { right: leaveButton.left; rightMargin: Theme.space2 * 2 + wordsButton.width; top: leaveButton.top }
        width: syncButton.implicitWidth
        height: syncButton.implicitHeight
        radius: width / 2
        color: Theme.surface
        opacity: root.controlsShown && root.lyrics.canSync ? 0.9 : 0
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: Theme.durationNormal * 1.5 } }
        IconButton {
            id: syncButton
            icon: "sync-lyrics"
            tooltip: root.lyrics.synced ? qsTr("Time the lyrics again") : qsTr("Sync lyrics")
            iconSize: Theme.iconSmall
            padding: Theme.space2
            onClicked: { root.lyrics.shown = true; root.lyrics.startSync() }
        }
    }
    Rectangle {
        anchors { right: leaveButton.left; rightMargin: Theme.space2; top: leaveButton.top }
        width: wordsButton.implicitWidth
        height: wordsButton.implicitHeight
        radius: width / 2
        color: Theme.surface
        opacity: root.controlsShown && root.lyrics.available ? 0.9 : 0
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: Theme.durationNormal * 1.5 } }
        IconButton {
            id: wordsButton
            icon: "lyrics"
            tooltip: root.lyrics.shown ? qsTr("Hide lyrics") : qsTr("Show lyrics")
            dimmed: !root.lyrics.shown
            iconSize: Theme.iconSmall
            padding: Theme.space2
            onClicked: root.lyrics.shown = !root.lyrics.shown
        }
    }
    Rectangle {
        id: leaveButton
        anchors { right: parent.right; top: parent.top; margins: Theme.space3 }
        width: leave.implicitWidth
        height: leave.implicitHeight
        radius: width / 2
        color: Theme.surface
        opacity: root.controlsShown ? 0.9 : 0
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: Theme.durationNormal * 1.5 } }
        IconButton {
            id: leave
            icon: "fullscreen-exit"
            tooltip: qsTr("Leave full screen")
            iconSize: Theme.iconSmall
            padding: Theme.space2
            onClicked: root.exitRequested()
        }
    }

    // ---- the bar: progress over the whole width; below it the track, the controls and the volume
    TextMetrics {
        id: times
        font.pixelSize: Theme.fontBody
        text: root.player.duration >= 3600000 ? "0:00:00" : "00:00"
    }
    Rectangle {
        id: bar
        anchors { left: parent.left; right: parent.right }
        height: Theme.px(104)
        y: root.controlsShown ? root.height - height : root.height
        color: Theme.surface
        opacity: root.controlsShown ? 1 : 0
        visible: opacity > 0
        Behavior on y { NumberAnimation { duration: Theme.durationNormal * 1.5; easing.type: Easing.OutCubic } }
        Behavior on opacity { NumberAnimation { duration: Theme.durationNormal * 1.5 } }

        HoverHandler { id: barHover }
        MouseArea { anchors.fill: parent; hoverEnabled: true; onPositionChanged: root.wake() }

        Item {
            id: progress
            anchors { left: parent.left; right: parent.right; top: parent.top; leftMargin: Theme.space4; rightMargin: Theme.space4; topMargin: Theme.space2 }
            height: Theme.px(26)
            z: 2
            Text {
                id: elapsed
                anchors.verticalCenter: parent.verticalCenter
                width: Math.ceil(times.advanceWidth)
                text: Format.time(slider.pressed ? slider.dragValue * root.player.duration : root.player.position)
                color: Theme.text
                font.pixelSize: Theme.fontBody
            }
            Text {
                id: total
                anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                width: Math.ceil(times.advanceWidth)
                horizontalAlignment: Text.AlignRight
                text: Format.time(root.player.duration)
                color: Theme.text
                font.pixelSize: Theme.fontBody
            }
            ThinSlider {
                id: slider
                property real dragValue: 0
                anchors { left: elapsed.right; right: total.left; leftMargin: Theme.space3; rightMargin: Theme.space3; verticalCenter: parent.verticalCenter }
                enabled: root.player.hasTrack && root.player.duration > 0
                value: pressed ? dragValue : (root.player.duration > 0 ? root.player.position / root.player.duration : 0)
                bubbleText: Format.time(Math.max(0, hoverValue) * root.player.duration)
                onMoved: (v) => dragValue = v
                onCommitted: (v) => root.player.seek(Math.round(v * root.player.duration))
            }
        }

        Item {
            anchors { left: parent.left; right: parent.right; top: progress.bottom; bottom: parent.bottom; leftMargin: Theme.space4; rightMargin: Theme.space4 }

            Column {
                anchors { left: parent.left; right: controls.left; rightMargin: Theme.space4; verticalCenter: parent.verticalCenter }
                ElideText { width: Math.min(implicitWidth, parent.width); text: root.player.title; font.weight: Font.Bold }
                ElideText { width: Math.min(implicitWidth, parent.width); text: root.player.artist }
            }
            Row {
                id: controls
                anchors.centerIn: parent
                spacing: Theme.space2
                IconButton {
                    anchors.verticalCenter: parent.verticalCenter
                    icon: "shuffle"
                    tooltip: qsTr("Shuffle")
                    padding: Theme.space2
                    dimmed: !root.player.shuffle
                    active: root.player.hasTrack
                    onClicked: root.player.toggleShuffle()
                }
                IconButton {
                    anchors.verticalCenter: parent.verticalCenter
                    icon: "previous"
                    tooltip: qsTr("Previous")
                    outlined: true
                    iconSize: Theme.iconSmall
                    padding: Theme.space2
                    active: root.player.canPrevious
                    onClicked: root.player.previous()
                }
                IconButton {
                    anchors.verticalCenter: parent.verticalCenter
                    icon: root.player.playing ? "pause" : "play"
                    tooltip: root.player.playing ? qsTr("Pause") : qsTr("Play")
                    outlined: true
                    padding: Theme.space2 + 2
                    active: root.player.hasTrack
                    onClicked: root.player.toggle()
                }
                IconButton {
                    anchors.verticalCenter: parent.verticalCenter
                    icon: "next"
                    tooltip: qsTr("Next")
                    outlined: true
                    iconSize: Theme.iconSmall
                    padding: Theme.space2
                    active: root.player.canNext
                    onClicked: root.player.next()
                }
                IconButton {
                    anchors.verticalCenter: parent.verticalCenter
                    icon: root.player.repeat === 2 ? "repeat-one" : "repeat"
                    tooltip: root.player.repeat === 0 ? qsTr("Repeat: off") : root.player.repeat === 1 ? qsTr("Repeat: all") : qsTr("Repeat: current track")
                    padding: Theme.space2
                    dimmed: root.player.repeat === 0
                    active: root.player.hasTrack
                    onClicked: root.player.cycleRepeat()
                }
            }
            Row {
                anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                spacing: Theme.space2
                IconButton {
                    anchors.verticalCenter: parent.verticalCenter
                    icon: (root.player.muted || root.player.volume <= 0) ? "volume-mute" : root.player.volume <= 0.5 ? "volume-low" : "volume"
                    tooltip: root.player.muted ? qsTr("Unmute") : qsTr("Mute")
                    iconSize: Theme.iconSmall
                    padding: Theme.space1
                    onClicked: root.player.toggleMute()
                }
                ThinSlider {
                    id: volume
                    anchors.verticalCenter: parent.verticalCenter
                    width: Math.max(Theme.px(60), Math.min(Theme.px(140), root.width * 0.1))
                    value: root.player.muted ? 0 : root.player.volume
                    onMoved: (v) => root.player.setVolume(v)
                }
                Item { width: Theme.space4; height: 1 }
                IconButton {
                    anchors.verticalCenter: parent.verticalCenter
                    icon: "queue"
                    tooltip: qsTr("Queue")
                    outlined: true
                    padding: Theme.space2
                    active: root.player.queueAvailable
                    onClicked: root.app.setPopup(root.app.popup === "queue" ? "" : "queue")
                }
            }
        }
    }
}
