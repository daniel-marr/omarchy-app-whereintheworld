import QtQuick
import Omarchy.Theme as Theme
import Omarchy.Ui as O

// Zoom in, zoom out and reset, in the map's bottom-left corner, on a
// window-coloured backing so the buttons read over any map.
Rectangle {
    id: root
    property var map

    implicitWidth: column.implicitWidth + Theme.Style.spacing.sm * 2
    implicitHeight: column.implicitHeight + Theme.Style.spacing.sm * 2
    radius: Theme.Style.cornerRadius
    color: Theme.Color.background
    border.width: Theme.Style.spacing.hairline
    border.color: Theme.Color.track

    Column {
        id: column
        x: Theme.Style.spacing.sm
        y: Theme.Style.spacing.sm
        spacing: Theme.Style.spacing.xxs

        O.IconButton { iconText: "\u{F0415}"; tooltipText: qsTr("Zoom in (+)"); onClicked: root.map.zoomBy(1.6) }
        O.IconButton { iconText: "\u{F0374}"; tooltipText: qsTr("Zoom out (-)"); onClicked: root.map.zoomBy(1 / 1.6) }
        O.IconButton { iconText: "\u{F01A4}"; tooltipText: qsTr("Reset the view (0)"); onClicked: root.map.resetView() }
    }
}
