import QtQuick
import QtQuick.Layouts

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
        color: root.firstRun ? theme.background : Qt.alpha(theme.background, 0.72)
        MouseArea { anchors.fill: parent; onClicked: if (!root.firstRun) root.done() }
    }

    SurfacePanel {
        anchors.centerIn: parent
        width: Math.min(460, root.width - theme.space * 8)
        height: body.implicitHeight + theme.space * 14
        MouseArea { anchors.fill: parent }

        ColumnLayout {
            id: body
            anchors.fill: parent
            anchors.margins: theme.space * 7
            spacing: theme.space * 4

            AppText {
                text: root.firstRun ? qsTr("Who's playing?") : qsTr("New player")
                font.pixelSize: theme.fontDisplay
                font.weight: Font.Bold
            }
            AppText {
                Layout.fillWidth: true
                text: root.firstRun ? qsTr("Scores are kept per player, on this computer. You can add more players later.")
                                    : qsTr("Scores are kept per player, on this computer.")
                color: theme.muted
                wrapMode: Text.WordWrap
                elide: Text.ElideNone
            }
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: Math.round(theme.fontBody * 2.8)
                radius: theme.radius
                color: theme.controlFill
                border.width: field.activeFocus ? 2 : theme.controlBorderWidth
                border.color: field.activeFocus ? theme.accent : theme.controlBorder
                TextInput {
                    id: field
                    anchors.fill: parent
                    anchors.leftMargin: theme.space * 3
                    anchors.rightMargin: theme.space * 3
                    verticalAlignment: TextInput.AlignVCenter
                    color: theme.foreground
                    selectionColor: theme.accent
                    selectedTextColor: theme.accentForeground
                    font.family: theme.fontFamily
                    font.pixelSize: theme.fontTitle
                    maximumLength: 40
                    Accessible.role: Accessible.EditableText
                    Accessible.name: qsTr("Name")
                    Keys.onReturnPressed: root.submit()
                    Keys.onEnterPressed: root.submit()
                    Keys.onEscapePressed: if (!root.firstRun) root.done()
                    AppText {
                        anchors.fill: parent
                        verticalAlignment: Text.AlignVCenter
                        visible: !field.text.length
                        text: qsTr("Name")
                        color: theme.muted
                        font.pixelSize: theme.fontTitle
                    }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: theme.space * 2.5
                Item { Layout.fillWidth: true }
                ActionButton { visible: !root.firstRun; text: qsTr("Cancel"); key: "Esc"; onClicked: root.done() }
                ActionButton {
                    variant: "primary"
                    text: root.firstRun ? qsTr("Start exploring") : qsTr("Add")
                    key: "Enter"
                    enabled: field.text.trim() !== ""
                    onClicked: root.submit()
                }
            }
        }
    }
}
