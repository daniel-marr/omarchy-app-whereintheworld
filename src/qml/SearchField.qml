import QtQuick
import "icons.js" as Icons

// Find a country, capital or sea. Results drop down under the field; arrows
// move through them, Enter picks, Escape gives the keyboard back to the map.
Rectangle {
    id: root
    signal picked(string id)
    property var results: []
    property int current: 0
    property alias input: input

    function focusField() {
        input.forceActiveFocus()
        input.selectAll()
    }
    function done() {
        input.text = ""
        results = []
        input.focus = false
        root.Window.window.contentItem.forceActiveFocus()
    }

    implicitHeight: Math.round(theme.fontBody * 2.3)
    radius: theme.radius
    color: theme.controlFill
    border.width: input.activeFocus ? 2 : theme.controlBorderWidth
    border.color: input.activeFocus ? theme.accent : theme.controlBorder

    Row {
        anchors.fill: parent
        anchors.leftMargin: theme.space * 2.5
        anchors.rightMargin: theme.space * 2
        spacing: theme.space * 2

        Icon {
            path: Icons.search
            size: theme.fontBody
            color: theme.muted
            anchors.verticalCenter: parent.verticalCenter
        }
        TextInput {
            id: input
            width: parent.width - x - slash.width - theme.space * 2
            anchors.verticalCenter: parent.verticalCenter
            color: theme.foreground
            selectionColor: theme.accent
            selectedTextColor: theme.accentForeground
            font.family: theme.fontFamily
            font.pixelSize: theme.fontBody
            clip: true
            Accessible.role: Accessible.EditableText
            Accessible.name: qsTr("Find a country, capital or sea")

            AppText {
                anchors.fill: parent
                verticalAlignment: Text.AlignVCenter
                visible: !input.text.length
                text: qsTr("Find a country, capital or sea")
                color: theme.muted
            }

            onTextChanged: {
                root.results = app.search(text)
                root.current = 0
            }
            Keys.onDownPressed: root.current = Math.min(root.current + 1, root.results.length - 1)
            Keys.onUpPressed: root.current = Math.max(root.current - 1, 0)
            Keys.onReturnPressed: pickCurrent()
            Keys.onEnterPressed: pickCurrent()
            Keys.onEscapePressed: root.done()

            function pickCurrent() {
                if (root.results.length) {
                    const id = root.results[root.current].id
                    root.done()
                    root.picked(id)
                }
            }
        }
        KeyCap {
            id: slash
            text: "/"
            visible: !input.activeFocus
            anchors.verticalCenter: parent.verticalCenter
        }
    }

    SurfacePanel {
        visible: input.activeFocus && root.results.length > 0
        anchors.top: parent.bottom
        anchors.topMargin: theme.space
        anchors.left: parent.left
        anchors.right: parent.right
        height: list.height + theme.space * 2
        z: 100

        Column {
            id: list
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: theme.space

            Repeater {
                model: root.results
                delegate: Rectangle {
                    required property var modelData
                    required property int index
                    width: list.width
                    height: Math.round(theme.fontBody * 2.6)
                    radius: theme.radiusSmall
                    color: index === root.current ? theme.selectedFill : rowMouse.containsMouse ? theme.hoverFill : "transparent"

                    Row {
                        anchors.left: parent.left
                        anchors.leftMargin: theme.space * 2
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: theme.space * 2.5

                        FlagImage {
                            flagWidth: theme.fontBody * 1.6
                            source: modelData.flag
                            visible: modelData.flag !== ""
                            anchors.verticalCenter: parent.verticalCenter
                        }
                        Rectangle {
                            visible: modelData.flag === ""
                            width: theme.fontBody * 1.6
                            height: width * 3 / 4
                            radius: theme.radiusSmall
                            color: theme.ocean
                            border.width: 1
                            border.color: theme.divider
                            anchors.verticalCenter: parent.verticalCenter
                        }
                        AppText {
                            text: modelData.name
                            font.weight: Font.DemiBold
                            anchors.verticalCenter: parent.verticalCenter
                        }
                        AppText {
                            text: modelData.detail
                            color: theme.muted
                            font.pixelSize: theme.fontSmall
                            anchors.verticalCenter: parent.verticalCenter
                        }
                    }
                    MouseArea {
                        id: rowMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            const id = modelData.id
                            root.done()
                            root.picked(id)
                        }
                    }
                }
            }
        }
    }
}
