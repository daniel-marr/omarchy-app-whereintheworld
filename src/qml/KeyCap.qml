import QtQuick

// A keyboard key, shown next to the action it triggers.
Rectangle {
    id: root
    property string text
    property bool onAccent: false

    implicitWidth: Math.max(label.implicitWidth + theme.space * 3, implicitHeight)
    implicitHeight: label.implicitHeight + theme.space
    radius: theme.radiusSmall
    color: "transparent"
    border.width: 1
    border.color: onAccent ? Qt.alpha(theme.accentForeground, 0.45) : theme.divider

    AppText {
        id: label
        anchors.centerIn: parent
        text: root.text
        font.pixelSize: theme.fontCaption
        color: root.onAccent ? theme.accentForeground : theme.muted
    }
}
