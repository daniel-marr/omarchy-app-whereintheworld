import QtQuick
import QtQuick.Layouts
import Omarchy.Theme as Theme
import Omarchy.Ui as O

// Asks for a player's name: on first launch, and for "New player".
Item {
    id: root
    property bool firstRun: false
    signal done()

    function open() {
        field.text = ""
        visible = true
        field.forceActiveFocus()
    }
    function submit() {
        if (field.text.trim() === "")
            return
        players.add(field.text)
        root.done()
    }

    visible: false
    onVisibleChanged: if (visible) field.forceActiveFocus()

    Rectangle {
        anchors.fill: parent
        color: root.firstRun ? Theme.Color.background : Theme.Color.scrim
        MouseArea { anchors.fill: parent; onClicked: if (!root.firstRun) root.done() }
    }

    // Clicks on the card don't fall through to the scrim.
    MouseArea { anchors.fill: card }

    O.Card {
        id: card
        anchors.centerIn: parent
        width: Math.min(460, root.width - Theme.Style.spacing.huge * 2)

        O.Heading {
            level: "display"
            text: root.firstRun ? qsTr("Who's playing?") : qsTr("New player")
            Layout.fillWidth: true
        }
        AppText {
            Layout.fillWidth: true
            text: root.firstRun ? qsTr("Scores are kept per player, on this computer. You can add more players later.")
                                : qsTr("Scores are kept per player, on this computer.")
            color: Theme.Color.textDim
            wrapMode: Text.WordWrap
            elide: Text.ElideNone
        }
        O.TextField {
            id: field
            Layout.fillWidth: true
            placeholderText: qsTr("Name")
            maximumLength: 40
            Accessible.name: qsTr("Name")
            Keys.onReturnPressed: root.submit()
            Keys.onEnterPressed: root.submit()
            Keys.onEscapePressed: if (!root.firstRun) root.done()
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.Style.spacing.lg
            Item { Layout.fillWidth: true }
            O.Button {
                visible: !root.firstRun
                bordered: true
                text: qsTr("Cancel")
                tooltipText: qsTr("Cancel (Esc)")
                onClicked: root.done()
            }
            O.Button {
                bordered: true
                selected: true
                text: root.firstRun ? qsTr("Start exploring") : qsTr("Add")
                enabled: field.text.trim() !== ""
                onClicked: root.submit()
            }
        }
    }
}
