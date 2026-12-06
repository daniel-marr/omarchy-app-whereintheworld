import QtQuick
import QtQuick.Layouts

// Every shortcut, on ?.
Item {
    id: root
    signal closed()

    readonly property var groups: [
        { title: qsTr("Anywhere"), keys: [
            ["?", qsTr("Show or hide this list")],
            ["Q", qsTr("Quit")],
            ["M", qsTr("Sound on or off")],
            ["G", qsTr("Switch map and globe")],
            ["/", qsTr("Find a country, capital or sea")],
            ["Esc", qsTr("Close, go back or quit the quiz")]
        ] },
        { title: qsTr("Exploring"), keys: [
            ["Space", qsTr("Start a quiz")],
            ["1 – 8", qsTr("Pick a region")],
            ["L", qsTr("Names on or off")],
            ["+ −", qsTr("Zoom in and out")],
            ["0", qsTr("Reset the view")],
            ["← ↑ → ↓", qsTr("Pan the map or spin the globe")]
        ] },
        { title: qsTr("In a quiz"), keys: [
            [qsTr("Click"), qsTr("Answer on the map")],
            ["1 – 4", qsTr("Pick a currency")],
            ["H", qsTr("Hint, on Soft")]
        ] },
        { title: qsTr("Results"), keys: [
            ["Space", qsTr("Practise the ones you missed")],
            ["R", qsTr("Play the same quiz again")]
        ] }
    ]

    Rectangle {
        anchors.fill: parent
        color: Qt.alpha(theme.background, 0.78)
        MouseArea { anchors.fill: parent; onClicked: root.closed() }
    }

    SurfacePanel {
        anchors.centerIn: parent
        width: Math.min(820, root.width - theme.space * 8)
        height: Math.min(body.implicitHeight + theme.space * 14, root.height - theme.space * 8)
        MouseArea { anchors.fill: parent }

        Flickable {
            anchors.fill: parent
            anchors.margins: theme.space * 7
            contentHeight: body.implicitHeight
            clip: true

            ColumnLayout {
                id: body
                width: parent.width
                spacing: theme.space * 5

                AppText { text: qsTr("Keyboard shortcuts"); font.pixelSize: theme.fontDisplay; font.weight: Font.Bold }

                GridLayout {
                    columns: root.width < 760 ? 1 : 2
                    columnSpacing: theme.space * 10
                    rowSpacing: theme.space * 6
                    Layout.fillWidth: true

                    Repeater {
                        model: root.groups
                        delegate: ColumnLayout {
                            required property var modelData
                            spacing: theme.space * 2.5
                            Layout.fillWidth: true
                            Layout.alignment: Qt.AlignTop
                            SectionLabel { text: modelData.title }
                            Repeater {
                                model: modelData.keys
                                delegate: RowLayout {
                                    required property var modelData
                                    spacing: theme.space * 3
                                    Layout.fillWidth: true
                                    Item {
                                        Layout.preferredWidth: theme.fontBody * 6
                                        implicitHeight: cap.implicitHeight
                                        KeyCap { id: cap; text: modelData[0] }
                                    }
                                    AppText { text: modelData[1]; Layout.fillWidth: true }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
