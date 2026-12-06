import QtQuick
import QtQuick.Controls

// A square button with just an icon, and its name as a tooltip.
Rectangle {
    id: root
    property string icon
    property string tip
    property bool active: false
    property bool framed: false
    property color iconColor: active ? theme.foreground : theme.muted
    signal clicked()

    implicitWidth: Math.round(theme.fontBody * 2.4)
    implicitHeight: implicitWidth
    radius: theme.radius
    opacity: enabled ? 1 : 0.45
    activeFocusOnTab: enabled
    color: mouse.pressed ? theme.pressedFill : active ? theme.selectedFill : mouse.containsMouse ? theme.hoverFill
         : framed ? theme.panel : "transparent"
    border.width: activeFocus ? 2 : framed ? 1 : 0
    border.color: activeFocus ? theme.accent : theme.divider

    Accessible.role: Accessible.Button
    Accessible.name: tip
    Keys.onReturnPressed: root.clicked()

    ToolTip.visible: mouse.containsMouse && tip !== ""
    ToolTip.text: tip
    ToolTip.delay: 500

    Icon {
        anchors.centerIn: parent
        path: root.icon
        size: theme.fontBody + 4
        color: root.iconColor
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: root.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: root.clicked()
    }
}
