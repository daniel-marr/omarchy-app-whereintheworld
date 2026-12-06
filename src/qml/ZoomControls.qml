import QtQuick
import "icons.js" as Icons

Column {
    id: root
    property var map
    spacing: theme.space * 1.5

    IconButton { framed: true; icon: Icons.plus; tip: qsTr("Zoom in (+)"); onClicked: root.map.zoomBy(1.6) }
    IconButton { framed: true; icon: Icons.minus; tip: qsTr("Zoom out (-)"); onClicked: root.map.zoomBy(1 / 1.6) }
    IconButton { framed: true; icon: Icons.target; tip: qsTr("Reset the view (0)"); onClicked: root.map.resetView() }
}
