import QtQuick
import QtQuick.Layouts

// Asks before anything is thrown away, and says exactly what.
Item {
    id: root
    property string title
    property string body
    property string confirmText: qsTr("OK")
    property bool destructive: false
    signal confirmed()
    signal cancelled()

    onVisibleChanged: if (visible) panel.forceActiveFocus()

    Rectangle {
        anchors.fill: parent
        color: Qt.alpha(theme.background, 0.72)
        MouseArea { anchors.fill: parent; onClicked: root.cancelled() }
    }

    SurfacePanel {
        id: panel
        anchors.centerIn: parent
        width: Math.min(460, root.width - theme.space * 8)
        height: content.implicitHeight + theme.space * 14
        focus: true
        Keys.onEscapePressed: root.cancelled()
        Keys.onReturnPressed: root.confirmed()
        Keys.onEnterPressed: root.confirmed()
        MouseArea { anchors.fill: parent }

        ColumnLayout {
            id: content
            anchors.fill: parent
            anchors.margins: theme.space * 7
            spacing: theme.space * 4
            AppText { text: root.title; font.pixelSize: theme.fontHeading; font.weight: Font.Bold; Layout.fillWidth: true; wrapMode: Text.WordWrap }
            AppText {
                text: root.body
                visible: root.body !== ""
                color: theme.muted
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                elide: Text.ElideNone
                lineHeight: 1.3
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: theme.space * 2.5
                Item { Layout.fillWidth: true }
                ActionButton { text: qsTr("Cancel"); key: "Esc"; onClicked: root.cancelled() }
                ActionButton {
                    variant: "primary"
                    text: root.confirmText
                    key: "Enter"
                    color: root.destructive ? theme.wrong : (hovered ? Qt.lighter(theme.accent, 1.08) : theme.accent)
                    textColor: root.destructive ? "white" : theme.accentForeground
                    onClicked: root.confirmed()
                }
            }
        }
    }
}
