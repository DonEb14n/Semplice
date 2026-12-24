import QtQuick
import QtQuick.Controls.Basic

// Sort and filter of the tracks of a playlist: the menu of the Albums tab (UI doc p.10) adapted to tracks. The filter is the type of
// the album a track belongs to, "Year" is that album's year. Underlined = chosen / shown.
FadePopup {
    id: menu

    required property var view       // the TrackTableModel of the page
    property double closedAt: 0
    onAboutToHide: closedAt = Date.now()
    function toggle() { if (visible) close(); else if (Date.now() - closedAt > 250) open() }

    padding: Theme.space3
    background: PopupSurface {}
    contentItem: Column {
        spacing: 2
        width: Theme.px(200)

        // ---- Sort, with the two direction arrows (the active one is dark)
        Row {
            spacing: Theme.space1
            ElideText { anchors.verticalCenter: parent.verticalCenter; text: qsTr("Sort"); font.weight: Font.Bold }
            IconButton {
                anchors.verticalCenter: parent.verticalCenter
                icon: "arrow-down"
                iconSize: Theme.iconSmall
                padding: Theme.space1
                dimmed: !menu.view.sortDown
                tooltip: menu.view.sortKey === 0 ? qsTr("As in the playlist") : menu.view.sortKey === 3 ? qsTr("Newest year first") : qsTr("A to Z")
                onClicked: menu.view.setSortDown(true)
            }
            IconButton {
                anchors.verticalCenter: parent.verticalCenter
                icon: "arrow-up"
                iconSize: Theme.iconSmall
                padding: Theme.space1
                dimmed: menu.view.sortDown
                tooltip: menu.view.sortKey === 0 ? qsTr("Backwards") : menu.view.sortKey === 3 ? qsTr("Oldest year first") : qsTr("Z to A")
                onClicked: menu.view.setSortDown(false)
            }
        }
        Repeater {
            model: [{ "key": 0, "label": qsTr("Playlist order") }, { "key": 1, "label": qsTr("Alphabetical") },
                    { "key": 2, "label": qsTr("Artist") }, { "key": 3, "label": qsTr("Year") }]
            delegate: ElideText {
                required property var modelData
                width: parent.width
                text: modelData.label
                font.underline: menu.view.sortKey === modelData.key
                underlineOnHover: true
                onClicked: menu.view.chooseSort(modelData.key)
            }
        }

        // ---- Filter: the album types that are shown are underlined (all by default)
        ElideText { width: parent.width; text: qsTr("Filter"); font.weight: Font.Bold; topPadding: Theme.space2 }
        Repeater {
            model: [{ "type": 1, "label": qsTr("Album") }, { "type": 0, "label": qsTr("Single") },
                    { "type": 2, "label": qsTr("EP") }, { "type": 3, "label": qsTr("Live") },
                    { "type": 4, "label": qsTr("Compilation") }, { "type": 5, "label": qsTr("Other") }]
            delegate: ElideText {
                required property var modelData
                width: parent.width
                text: modelData.label
                font.underline: (menu.view.typeMask & (1 << modelData.type)) !== 0
                underlineOnHover: true
                onClicked: menu.view.toggleType(modelData.type)
            }
        }
        PillButton {
            visible: menu.view.viewActive
            text: qsTr("Reset")
            onClicked: menu.view.resetView()
        }
    }
}
