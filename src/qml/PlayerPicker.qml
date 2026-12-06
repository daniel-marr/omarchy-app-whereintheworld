import QtQuick

// The current player in the top bar, and a list to switch player.
// Local accounts only: this file goes when OmaEdu arrives (see players.h).
Item {
    id: root
    signal addPlayer()
    property bool open: false
    property bool compact: false

    implicitWidth: chip.implicitWidth
    implicitHeight: chip.implicitHeight

    ActionButton {
        id: chip
        variant: "ghost"
        text: players.currentName
        implicitWidth: chipRow.implicitWidth + theme.space * 4
        onClicked: root.open = !root.open
        Accessible.name: qsTr("Player: %1").arg(players.currentName)

        Row {
            id: chipRow
            anchors.centerIn: parent
            spacing: theme.space * 2
            PlayerBadge {
                name: players.currentName
                colour: players.currentColour
                anchors.verticalCenter: parent.verticalCenter
            }
            AppText {
                visible: !root.compact
                text: players.currentName
                anchors.verticalCenter: parent.verticalCenter
            }
        }
        // The button's own label is replaced by the badge row.
        textColor: "transparent"
    }

    SurfacePanel {
        visible: root.open
        anchors.top: chip.bottom
        anchors.topMargin: theme.space
        anchors.right: chip.right
        width: Math.max(theme.fontBody * 14, chip.width)
        height: column.implicitHeight + theme.space * 2
        z: 100

        Column {
            id: column
            anchors.fill: parent
            anchors.margins: theme.space

            Repeater {
                model: players.list
                delegate: Rectangle {
                    required property var modelData
                    width: column.width
                    height: Math.round(theme.fontBody * 2.6)
                    radius: theme.radiusSmall
                    color: modelData.id === players.currentId ? theme.selectedFill : rowMouse.containsMouse ? theme.hoverFill : "transparent"
                    Row {
                        anchors.left: parent.left
                        anchors.leftMargin: theme.space * 2
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: theme.space * 2
                        PlayerBadge { name: modelData.name; colour: modelData.colour; anchors.verticalCenter: parent.verticalCenter }
                        AppText { text: modelData.name; anchors.verticalCenter: parent.verticalCenter }
                    }
                    MouseArea {
                        id: rowMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            players.setCurrent(modelData.id)
                            root.open = false
                        }
                    }
                }
            }
            Rectangle {
                width: column.width
                height: Math.round(theme.fontBody * 2.6)
                radius: theme.radiusSmall
                color: addMouse.containsMouse ? theme.hoverFill : "transparent"
                AppText {
                    anchors.left: parent.left
                    anchors.leftMargin: theme.space * 2
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("New player")
                    color: theme.muted
                }
                MouseArea {
                    id: addMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        root.open = false
                        root.addPlayer()
                    }
                }
            }
        }
    }
}
