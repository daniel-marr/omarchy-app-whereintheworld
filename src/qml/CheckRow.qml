import QtQuick

// A labelled checkbox; the whole row is the target.
Item {
    id: root
    property string text
    property string detail
    property bool checked: false
    signal toggled(bool checked)

    implicitWidth: label.implicitWidth + box.width + theme.space * 3
    implicitHeight: Math.max(box.height, labels.implicitHeight) + theme.space * 2
    activeFocusOnTab: true

    Accessible.role: Accessible.CheckBox
    Accessible.name: text
    Accessible.checked: checked
    Keys.onSpacePressed: root.toggled(!root.checked)

    Column {
        id: labels
        anchors.left: parent.left
        anchors.right: box.left
        anchors.rightMargin: theme.space * 3
        anchors.verticalCenter: parent.verticalCenter
        spacing: 2
        AppText { id: label; text: root.text; width: parent.width }
        AppText {
            visible: root.detail !== ""
            text: root.detail
            width: parent.width
            wrapMode: Text.WordWrap
            font.pixelSize: theme.fontSmall
            color: theme.muted
        }
    }

    Rectangle {
        id: box
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        width: Math.round(theme.fontBody * 1.3)
        height: width
        radius: theme.radiusSmall
        color: root.checked ? theme.accent : mouse.containsMouse ? theme.hoverFill : theme.controlFill
        border.width: root.activeFocus ? 2 : root.checked ? 0 : theme.controlBorderWidth
        border.color: root.activeFocus ? theme.accent : theme.controlBorder

        Icon {
            anchors.centerIn: parent
            visible: root.checked
            path: "M5 12l5 5l9 -10"
            size: parent.width - 4
            stroke: 3
            color: theme.accentForeground
        }
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.toggled(!root.checked)
    }
}
