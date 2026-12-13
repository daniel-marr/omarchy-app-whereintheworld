import QtQuick
import Omarchy.Theme as Theme
import Omarchy.Ui as O

// The current player in the top bar, and a menu to switch player.
// Local accounts only: this file goes when OmaEdu arrives (see players.h).
Item {
    id: root
    signal addPlayer()
    property bool open: false
    property bool compact: false

    implicitWidth: chip.implicitWidth
    implicitHeight: chip.implicitHeight

    Row {
        id: chip
        spacing: Theme.Style.spacing.sm
        PlayerBadge {
            name: players.currentName
            colour: players.currentColour
            anchors.verticalCenter: parent.verticalCenter
        }
        O.Button {
            id: button
            text: root.compact ? "" : players.currentName
            iconText: root.compact ? "\u{F0140}" : ""
            tooltipText: qsTr("Player: %1").arg(players.currentName)
            anchors.verticalCenter: parent.verticalCenter
            onClicked: menu.opened ? menu.close() : menu.open()
        }
    }

    O.Menu {
        id: menu
        parent: root.Window.window ? root.Window.window.contentItem : null
        trigger: button
        onOpenedChanged: root.open = opened

        Repeater {
            model: players.list
            delegate: O.MenuItem {
                required property var modelData
                text: modelData.name
                checkable: true
                exclusive: true
                checked: modelData.id === players.currentId
                onTriggered: players.setCurrent(modelData.id)
            }
        }
        O.MenuSeparator {}
        O.MenuItem { text: qsTr("New player"); iconText: "\u{F0415}"; onTriggered: root.addPlayer() }
    }
}
