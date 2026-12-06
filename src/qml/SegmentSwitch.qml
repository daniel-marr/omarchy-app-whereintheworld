import QtQuick

// Two or three mutually exclusive options side by side.
Rectangle {
    id: root
    property var options: []      // [{key, label}]
    property string value
    signal picked(string key)

    implicitWidth: row.implicitWidth + 2
    implicitHeight: Math.round(theme.fontBody * 2.3)
    radius: theme.radius
    color: theme.controlFill
    border.width: theme.controlBorderWidth
    border.color: theme.controlBorder
    clip: true

    Row {
        id: row
        anchors.fill: parent
        anchors.margins: 1

        Repeater {
            model: root.options
            delegate: Rectangle {
                required property var modelData
                readonly property bool selected: modelData.key === root.value
                width: Math.max(label.implicitWidth + theme.space * 6, theme.fontBody * 4)
                height: row.height
                radius: Math.max(0, theme.radius - 1)
                color: selected ? theme.accent : mouse.containsMouse ? theme.hoverFill : "transparent"

                Accessible.role: Accessible.RadioButton
                Accessible.name: modelData.label
                Accessible.checked: selected

                AppText {
                    id: label
                    anchors.centerIn: parent
                    text: modelData.label
                    color: parent.selected ? theme.accentForeground : theme.foreground
                    font.weight: parent.selected ? Font.DemiBold : Font.Normal
                }
                MouseArea {
                    id: mouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.picked(modelData.key)
                }
            }
        }
    }
}
