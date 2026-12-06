import QtQuick

// The regions as chips over the map, 1 to 8 on the keyboard. Scrolls
// sideways when the window is too narrow for all of them.
Flickable {
    id: root
    property string region
    signal picked(string key)

    height: row.height
    contentWidth: row.width
    contentHeight: row.height
    flickableDirection: Flickable.HorizontalFlick
    boundsBehavior: Flickable.StopAtBounds
    clip: true

    Row {
        id: row
        spacing: theme.space * 1.5

        Repeater {
            model: app.namesRevision >= 0 ? app.regions() : []
            delegate: Rectangle {
                required property var modelData
                required property int index
                readonly property bool selected: modelData.key === root.region
                width: label.implicitWidth + theme.space * 6
                height: Math.round(theme.fontBody * 2.3)
                radius: theme.radius
                color: selected ? theme.panel : mouse.containsMouse ? Qt.tint(theme.background, theme.hoverFill) : theme.background
                border.width: selected ? 2 : 1
                border.color: selected ? theme.accent : theme.divider

                Accessible.role: Accessible.RadioButton
                Accessible.name: modelData.name
                Accessible.checked: selected

                AppText {
                    id: label
                    anchors.centerIn: parent
                    text: modelData.name
                    color: parent.selected ? theme.foreground : theme.muted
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
