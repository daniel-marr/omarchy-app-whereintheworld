import QtQuick
import QtQuick.Layouts

// Players, quiz and map defaults, and a note on where the look comes from.
Rectangle {
    id: screen
    signal addPlayer()
    signal removePlayer(string id, string name, int runs)
    property string renaming: ""

    color: theme.background

    Flickable {
        anchors.fill: parent
        contentHeight: grid.implicitHeight + theme.space * 16
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        GridLayout {
            id: grid
            x: theme.space * 10
            y: theme.space * 8
            width: Math.min(parent.width - theme.space * 20, 1200)
            columns: screen.width < 1000 ? 1 : 2
            columnSpacing: theme.space * 10
            rowSpacing: theme.space * 8

            ColumnLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                spacing: theme.space * 7

                AppText { text: qsTr("Settings"); font.pixelSize: theme.fontDisplay; font.weight: Font.Bold }

                // Local accounts only; this section goes when OmaEdu arrives.
                ColumnLayout {
                    visible: players.canManage
                    spacing: theme.space * 2.5
                    Layout.fillWidth: true
                    SectionLabel { text: qsTr("Players") }
                    SurfacePanel {
                        Layout.fillWidth: true
                        implicitHeight: list.implicitHeight
                        ColumnLayout {
                            id: list
                            anchors.left: parent.left
                            anchors.right: parent.right
                            spacing: 0
                            Repeater {
                                model: players.list
                                delegate: ColumnLayout {
                                    required property var modelData
                                    required property int index
                                    spacing: 0
                                    Layout.fillWidth: true
                                    Rectangle { visible: index > 0; Layout.fillWidth: true; height: 1; color: theme.divider }
                                    RowLayout {
                                        Layout.fillWidth: true
                                        Layout.margins: theme.space * 3
                                        spacing: theme.space * 3
                                        PlayerBadge { name: modelData.name; colour: modelData.colour }
                                        AppText {
                                            visible: screen.renaming !== modelData.id
                                            text: modelData.name
                                            font.weight: Font.DemiBold
                                            Layout.fillWidth: true
                                        }
                                        Rectangle {
                                            visible: screen.renaming === modelData.id
                                            Layout.fillWidth: true
                                            implicitHeight: Math.round(theme.fontBody * 2.3)
                                            radius: theme.radius
                                            color: theme.controlFill
                                            border.width: 2
                                            border.color: theme.accent
                                            TextInput {
                                                id: rename
                                                anchors.fill: parent
                                                anchors.leftMargin: theme.space * 2.5
                                                verticalAlignment: TextInput.AlignVCenter
                                                text: modelData.name
                                                color: theme.foreground
                                                font.family: theme.fontFamily
                                                font.pixelSize: theme.fontBody
                                                maximumLength: 40
                                                onVisibleChanged: if (visible) { selectAll(); forceActiveFocus() }
                                                Keys.onReturnPressed: { players.rename(modelData.id, text); screen.renaming = "" }
                                                Keys.onEscapePressed: screen.renaming = ""
                                            }
                                        }
                                        AppText {
                                            text: qsTr("%n runs", "", players.runCount(modelData.id))
                                            color: theme.muted
                                            font.pixelSize: theme.fontSmall
                                        }
                                        ActionButton {
                                            text: screen.renaming === modelData.id ? qsTr("Save") : qsTr("Rename")
                                            onClicked: {
                                                if (screen.renaming === modelData.id) {
                                                    players.rename(modelData.id, rename.text)
                                                    screen.renaming = ""
                                                } else {
                                                    screen.renaming = modelData.id
                                                }
                                            }
                                        }
                                        ActionButton {
                                            text: qsTr("Remove")
                                            onClicked: screen.removePlayer(modelData.id, modelData.name, players.runCount(modelData.id))
                                        }
                                    }
                                }
                            }
                        }
                    }
                    RowLayout {
                        spacing: theme.space * 3
                        ActionButton { text: qsTr("+ New player"); onClicked: screen.addPlayer() }
                        AppText { text: qsTr("Names and scores stay on this computer."); color: theme.muted }
                    }
                }

                ColumnLayout {
                    spacing: theme.space * 3
                    Layout.fillWidth: true
                    SectionLabel { text: qsTr("Quiz and map") }
                    RowLayout {
                        Layout.fillWidth: true
                        AppText { text: qsTr("Help level"); Layout.fillWidth: true }
                        SegmentSwitch {
                            options: [{ key: "soft", label: qsTr("Soft") }, { key: "hard", label: qsTr("Hard") }]
                            value: settings.hard ? "hard" : "soft"
                            onPicked: key => settings.hard = key === "hard"
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        AppText { text: qsTr("Open in"); Layout.fillWidth: true }
                        SegmentSwitch {
                            options: [{ key: "map", label: qsTr("Map") }, { key: "globe", label: qsTr("Globe") }]
                            value: settings.view
                            onPicked: key => settings.view = key
                        }
                    }
                    CheckRow {
                        Layout.fillWidth: true
                        text: qsTr("Keep found places marked")
                        checked: settings.sticky
                        onToggled: checked => settings.sticky = checked
                    }
                    CheckRow {
                        Layout.fillWidth: true
                        text: qsTr("Show names while exploring")
                        checked: settings.labels
                        onToggled: checked => settings.labels = checked
                    }
                    CheckRow {
                        Layout.fillWidth: true
                        enabled: sound.available
                        opacity: enabled ? 1 : 0.5
                        text: qsTr("Sounds")
                        detail: sound.available ? qsTr("Also M, or the speaker in the top bar.") : sound.problem
                        checked: settings.sound && sound.available
                        onToggled: checked => settings.sound = checked
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                Layout.topMargin: screen.width < 1000 ? 0 : theme.fontDisplay * 1.6 + theme.space * 7
                spacing: theme.space * 7

                ColumnLayout {
                    spacing: theme.space * 3
                    Layout.fillWidth: true
                    SectionLabel { text: qsTr("Map style") }
                    AppText {
                        Layout.fillWidth: true
                        text: qsTr("Change the style of the map and globe views.")
                        color: theme.muted
                        wrapMode: Text.WordWrap
                        elide: Text.ElideNone
                        lineHeight: 1.3
                    }
                    GridLayout {
                        Layout.fillWidth: true
                        columns: 3
                        columnSpacing: theme.space * 3
                        Repeater {
                            model: [
                                { key: "map", name: qsTr("Map"), detail: qsTr("Atlas colours") },
                                { key: "satellite", name: qsTr("Satellite"), detail: qsTr("NASA Blue Marble") },
                                { key: "theme", name: qsTr("Theme"), detail: qsTr("Follows Omarchy") }
                            ]
                            delegate: ColumnLayout {
                                id: card
                                required property var modelData
                                readonly property bool selected: settings.mapStyle === modelData.key
                                Layout.fillWidth: true
                                Layout.preferredWidth: 1
                                spacing: theme.space * 1.5

                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: Math.round(width * 0.56)
                                    radius: theme.radius
                                    color: theme.ocean
                                    clip: true
                                    border.width: card.selected ? 2 : 1
                                    border.color: card.selected ? theme.accent : theme.divider

                                    // A live preview, so Theme shows the theme in use now.
                                    Loader {
                                        anchors.fill: parent
                                        anchors.margins: parent.border.width
                                        active: settings.mapStyle !== undefined && card.modelData.key !== "satellite" && screen.visible
                                        sourceComponent: Component {
                                            StyledMap {
                                                look: card.modelData.key
                                                labels: false
                                                enabled: false
                                            }
                                        }
                                    }
                                    Image {
                                        visible: card.modelData.key === "satellite"
                                        anchors.fill: parent
                                        anchors.margins: parent.border.width
                                        source: visible ? "qrc:/imagery/earth.jpg" : ""
                                        sourceSize.width: 640
                                        fillMode: Image.PreserveAspectCrop
                                        asynchronous: true
                                    }
                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: settings.mapStyle = card.modelData.key
                                    }
                                    Accessible.role: Accessible.RadioButton
                                    Accessible.name: card.modelData.name
                                    Accessible.checked: card.selected
                                }
                                AppText { text: card.modelData.name; font.weight: card.selected ? Font.DemiBold : Font.Normal }
                                AppText { text: card.modelData.detail; color: theme.muted; font.pixelSize: theme.fontSmall }
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: omaedu.implicitHeight + theme.space * 10
                    radius: theme.radius
                    color: "transparent"
                    border.width: 1
                    border.color: theme.divider
                    ColumnLayout {
                        id: omaedu
                        anchors.fill: parent
                        anchors.margins: theme.space * 5
                        spacing: theme.space * 2.5
                        RowLayout {
                            spacing: theme.space * 2.5
                            AppText { text: "OmaEdu"; font.pixelSize: theme.fontTitle; font.weight: Font.DemiBold }
                            Rectangle {
                                implicitWidth: later.implicitWidth + theme.space * 3
                                implicitHeight: later.implicitHeight + theme.space
                                radius: theme.radiusSmall
                                color: theme.selectedFill
                                AppText { id: later; anchors.centerIn: parent; text: qsTr("Later"); font.pixelSize: theme.fontCaption }
                            }
                        }
                        AppText {
                            Layout.fillWidth: true
                            text: qsTr("Not connected. When the OmaEdu hub arrives, profiles, experience points and mastery move there, and the players above can be moved across or removed.")
                            color: theme.muted
                            wrapMode: Text.WordWrap
                            elide: Text.ElideNone
                            lineHeight: 1.3
                        }
                    }
                }

                ColumnLayout {
                    spacing: theme.space * 2
                    Layout.fillWidth: true
                    SectionLabel { text: qsTr("About") }
                    AppText { text: qsTr("Where in the World %1").arg(app.version) }
                    AppText {
                        Layout.fillWidth: true
                        text: qsTr("Map data from Natural Earth. Country facts from mledoze/countries (ODbL). Flags from flag-icons (MIT). Satellite imagery from NASA Blue Marble.")
                        color: theme.muted
                        font.pixelSize: theme.fontSmall
                        wrapMode: Text.WordWrap
                        elide: Text.ElideNone
                    }
                    Row {
                        spacing: theme.space * 1.5
                        Layout.topMargin: theme.space * 2
                        AppText { text: qsTr("Made with"); color: theme.muted }
                        AppText { text: "\u2665"; color: "#e5484d"; Accessible.name: qsTr("love") }
                        AppText {
                            text: "think3.co"
                            color: theme.accent
                            font.underline: linkMouse.containsMouse
                            Accessible.role: Accessible.Link
                            Accessible.name: "think3.co"
                            MouseArea {
                                id: linkMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: Qt.openUrlExternally("https://think3.co")
                            }
                        }
                    }
                }
            }
        }
    }
}
