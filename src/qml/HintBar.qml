import QtQuick

// The shortcuts that matter on this screen, along the bottom.
Rectangle {
    id: bar
    property var hints: []          // [{key, label}]
    property string trailing

    height: Math.round(theme.fontBody * 2.9)
    color: theme.background

    Rectangle {
        anchors.top: parent.top
        width: parent.width
        height: 1
        color: theme.divider
    }

    Row {
        anchors.left: parent.left
        anchors.leftMargin: theme.space * 4
        anchors.verticalCenter: parent.verticalCenter
        spacing: theme.space * 5
        clip: true
        width: parent.width - trailingText.implicitWidth - theme.space * 12

        Repeater {
            model: bar.hints
            delegate: Row {
                required property var modelData
                spacing: theme.space * 1.5
                KeyCap { text: modelData.key; anchors.verticalCenter: parent.verticalCenter }
                AppText {
                    text: modelData.label
                    color: theme.muted
                    font.pixelSize: theme.fontSmall
                    anchors.verticalCenter: parent.verticalCenter
                }
            }
        }
    }

    AppText {
        id: trailingText
        anchors.right: parent.right
        anchors.rightMargin: theme.space * 4
        anchors.verticalCenter: parent.verticalCenter
        text: bar.trailing
        color: theme.muted
        font.pixelSize: theme.fontSmall
    }
}
