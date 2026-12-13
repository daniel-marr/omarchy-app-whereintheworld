import QtQuick
import QtQuick.Layouts
import Omarchy.Theme as Theme
import Omarchy.Ui as O
import WhereInTheWorld

// Find a country, capital or sea. Results drop down under the field; arrows
// move through them, Enter picks, Escape gives the keyboard back to the map.
Item {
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
    function pick(id) {
        done()
        picked(id)
    }

    implicitHeight: input.implicitHeight

    O.TextField {
        id: input
        anchors.fill: parent
        rightPadding: slash.width + Theme.Style.spacing.xxl * 2
        placeholderText: qsTr("Find a country, capital or sea")
        Accessible.name: qsTr("Find a country, capital or sea")

        onTextChanged: {
            root.results = app.search(text)
            root.current = 0
        }
        Keys.onDownPressed: root.current = Math.min(root.current + 1, root.results.length - 1)
        Keys.onUpPressed: root.current = Math.max(root.current - 1, 0)
        Keys.onReturnPressed: if (root.results.length) root.pick(root.results[root.current].id)
        Keys.onEnterPressed: if (root.results.length) root.pick(root.results[root.current].id)
        Keys.onEscapePressed: root.done()
    }

    O.Keycap {
        id: slash
        key: "/"
        visible: !input.activeFocus
        anchors.right: parent.right
        anchors.rightMargin: Theme.Style.spacing.md
        anchors.verticalCenter: parent.verticalCenter
    }

    O.Card {
        visible: input.activeFocus && root.results.length > 0
        anchors.top: parent.bottom
        anchors.topMargin: Theme.Style.spacing.xs
        anchors.left: parent.left
        anchors.right: parent.right
        contentPadding: Theme.Style.spacing.sm
        spacing: 0
        z: 100

        Repeater {
            model: root.results
            delegate: O.ListRow {
                required property var modelData
                required property int index
                Layout.fillWidth: true
                title: modelData.name
                subtitle: modelData.detail
                hasCursor: index === root.current
                leading: Component {
                    Item {
                        implicitWidth: flagBox.width
                        implicitHeight: flagBox.height
                        FlagImage {
                            id: flagBox
                            flagWidth: Theme.Style.font.body * 1.6
                            source: modelData.flag
                            visible: modelData.flag !== ""
                        }
                        // Seas have no flag: the ocean colour stands in.
                        Rectangle {
                            visible: modelData.flag === ""
                            width: flagBox.width
                            height: flagBox.height
                            radius: flagBox.radius
                            color: MapPalette.ocean
                            border.width: 1
                            border.color: Theme.Color.track
                        }
                    }
                }
                onClicked: root.pick(modelData.id)
                onPointerMoved: root.current = index
            }
        }
    }
}
