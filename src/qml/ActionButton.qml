import QtQuick

// The app's one button. Primary fills with the accent; secondary is
// Omarchy's control chrome from shell.toml; ghost has no chrome until
// hovered. `active` shows a selected toggle.
Rectangle {
    id: root
    property string text
    property string variant: "secondary"
    property string key: ""
    property bool active: false
    property string icon: ""
    property string detail: ""
    property bool alignLeft: false
    property color textColor: variant === "primary" ? theme.accentForeground : theme.foreground
    signal clicked()

    readonly property bool hovered: mouse.containsMouse

    implicitHeight: detail !== "" ? content.implicitHeight + theme.space * 5 : Math.round(theme.fontBody * 2.6)
    // A left-aligned button with a description wraps its description to
    // whatever width it is given, so only its title decides its natural width.
    implicitWidth: (alignLeft ? titleRow.implicitWidth : content.implicitWidth) + theme.space * 7
    radius: theme.radius
    opacity: enabled ? 1 : 0.45
    activeFocusOnTab: enabled
    color: {
        if (variant === "primary")
            return mouse.pressed ? Qt.darker(theme.accent, 1.15) : hovered ? Qt.lighter(theme.accent, 1.08) : theme.accent
        if (active)
            return theme.selectedFill
        if (mouse.pressed)
            return theme.pressedFill
        if (hovered)
            return theme.hoverFill
        return variant === "ghost" ? "transparent" : theme.controlFill
    }
    border.width: activeFocus ? 2 : (variant === "secondary" || active) ? theme.controlBorderWidth : 0
    border.color: activeFocus ? theme.accent : active ? theme.accent : theme.controlBorder

    Accessible.role: Accessible.Button
    Accessible.name: text
    Keys.onReturnPressed: root.clicked()
    Keys.onEnterPressed: root.clicked()

    Column {
        id: content
        anchors.verticalCenter: parent.verticalCenter
        anchors.horizontalCenter: root.alignLeft ? undefined : parent.horizontalCenter
        anchors.left: root.alignLeft ? parent.left : undefined
        anchors.leftMargin: theme.space * 3.5
        width: root.alignLeft ? root.width - theme.space * 7 : implicitWidth
        spacing: theme.space

        Row {
            id: titleRow
            spacing: theme.space * 2
            anchors.horizontalCenter: root.alignLeft ? undefined : parent.horizontalCenter

            Icon {
                visible: root.icon !== ""
                path: root.icon
                size: theme.fontBody + 2
                color: root.textColor
                anchors.verticalCenter: parent.verticalCenter
            }
            AppText {
                text: root.text
                visible: root.text !== ""
                color: root.textColor
                font.weight: root.variant === "primary" || root.active ? Font.DemiBold : Font.Normal
                anchors.verticalCenter: parent.verticalCenter
            }
            KeyCap {
                visible: root.key !== ""
                text: root.key
                onAccent: root.variant === "primary"
                anchors.verticalCenter: parent.verticalCenter
            }
        }
        AppText {
            visible: root.detail !== ""
            text: root.detail
            width: parent.width
            wrapMode: Text.WordWrap
            font.pixelSize: theme.fontSmall
            color: theme.muted
        }
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: root.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: root.clicked()
    }
}
