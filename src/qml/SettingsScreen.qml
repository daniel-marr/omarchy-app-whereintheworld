import QtQuick
import QtQuick.Layouts
import Omarchy.Theme as Theme
import Omarchy.Ui as O
import WhereInTheWorld

// Players, quiz and map defaults, and a note on where the look comes from.
Rectangle {
    id: screen
    signal addPlayer()
    signal removePlayer(string id, string name, int runs)
    property string renaming: ""

    color: Theme.Color.background

    O.ScrollArea {
        anchors.fill: parent
        anchors.margins: Theme.Style.spacing.huge * 2
        maxHeight: height

        GridLayout {
            id: grid
            width: Math.min(parent.width - Theme.Style.spacing.huge, 1200)
            columns: screen.width < 1000 ? 1 : 2
            columnSpacing: Theme.Style.space(40)
            rowSpacing: Theme.Style.space(32)

            ColumnLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                spacing: Theme.Style.spacing.panelGap * 1.5

                O.Heading { level: "display"; text: qsTr("Settings"); Layout.fillWidth: true }

                // Local accounts only; this section goes when OmaEdu arrives.
                ColumnLayout {
                    visible: players.canManage
                    spacing: Theme.Style.spacing.lg
                    Layout.fillWidth: true
                    O.SectionHeader { text: qsTr("Players") }
                    O.Pane {
                        Layout.fillWidth: true
                        bordered: true
                        contentPadding: 0
                        spacing: 0
                        Repeater {
                            model: players.list
                            delegate: ColumnLayout {
                                required property var modelData
                                required property int index
                                spacing: 0
                                Layout.fillWidth: true
                                O.Separator { visible: index > 0; Layout.fillWidth: true }
                                RowLayout {
                                    Layout.fillWidth: true
                                    Layout.margins: Theme.Style.spacing.xl
                                    spacing: Theme.Style.spacing.xl
                                    PlayerBadge { name: modelData.name; colour: modelData.colour }
                                    AppText {
                                        visible: screen.renaming !== modelData.id
                                        text: modelData.name
                                        font.bold: true
                                        Layout.fillWidth: true
                                    }
                                    O.TextField {
                                        id: rename
                                        visible: screen.renaming === modelData.id
                                        Layout.fillWidth: true
                                        text: modelData.name
                                        maximumLength: 40
                                        onVisibleChanged: if (visible) { selectAll(); forceActiveFocus() }
                                        Keys.onReturnPressed: { players.rename(modelData.id, text); screen.renaming = "" }
                                        Keys.onEscapePressed: screen.renaming = ""
                                    }
                                    AppText {
                                        text: qsTr("%n runs", "", players.runCount(modelData.id))
                                        color: Theme.Color.textDim
                                        font.pixelSize: Theme.Style.font.bodySmall
                                    }
                                    O.Button {
                                        bordered: true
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
                                    O.Button {
                                        bordered: true
                                        text: qsTr("Remove")
                                        onClicked: screen.removePlayer(modelData.id, modelData.name, players.runCount(modelData.id))
                                    }
                                }
                            }
                        }
                    }
                    RowLayout {
                        spacing: Theme.Style.spacing.xl
                        O.Button { bordered: true; text: qsTr("+ New player"); onClicked: screen.addPlayer() }
                        AppText { text: qsTr("Names and scores stay on this computer."); color: Theme.Color.textDim }
                    }
                }

                ColumnLayout {
                    spacing: Theme.Style.spacing.md
                    Layout.fillWidth: true
                    O.SectionHeader { text: qsTr("Quiz and map") }
                    O.SettingRow {
                        Layout.fillWidth: true
                        label: qsTr("Help level")
                        O.ButtonGroup {
                            focusable: false
                            options: [{ value: "soft", label: qsTr("Soft") }, { value: "hard", label: qsTr("Hard") }]
                            value: settings.hard ? "hard" : "soft"
                            onChanged: value => settings.hard = value === "hard"
                        }
                    }
                    O.SettingRow {
                        Layout.fillWidth: true
                        label: qsTr("Open in")
                        O.ButtonGroup {
                            focusable: false
                            options: [{ value: "map", label: qsTr("Map") }, { value: "globe", label: qsTr("Globe") }]
                            value: settings.view
                            onChanged: value => settings.view = value
                        }
                    }
                    O.Toggle {
                        Layout.fillWidth: true
                        label: qsTr("Keep found places marked")
                        checked: settings.sticky
                        onClicked: settings.sticky = !settings.sticky
                    }
                    O.Toggle {
                        Layout.fillWidth: true
                        label: qsTr("Show names while exploring")
                        checked: settings.labels
                        onClicked: settings.labels = !settings.labels
                    }
                    O.Toggle {
                        Layout.fillWidth: true
                        enabled: sound.available
                        label: qsTr("Sounds")
                        description: sound.available ? qsTr("Also M, or the speaker in the top bar.") : sound.problem
                        checked: settings.sound && sound.available
                        onClicked: settings.sound = !settings.sound
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                Layout.topMargin: screen.width < 1000 ? 0 : Theme.Style.font.display * 1.6 + Theme.Style.spacing.panelGap * 1.5
                spacing: Theme.Style.spacing.panelGap * 1.5

                ColumnLayout {
                    spacing: Theme.Style.spacing.xl
                    Layout.fillWidth: true
                    O.SectionHeader { text: qsTr("Map style") }
                    AppText {
                        Layout.fillWidth: true
                        text: qsTr("Change the style of the map and globe views.")
                        color: Theme.Color.textDim
                        wrapMode: Text.WordWrap
                        elide: Text.ElideNone
                    }
                    GridLayout {
                        Layout.fillWidth: true
                        columns: 3
                        columnSpacing: Theme.Style.spacing.xl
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
                                spacing: Theme.Style.spacing.md

                                // A live preview, so Theme shows the theme in use now.
                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: Math.round(width * 0.56)
                                    radius: Theme.Style.cornerRadius
                                    color: MapPalette.ocean
                                    clip: true
                                    border.width: card.selected ? 2 : 1
                                    border.color: card.selected ? Theme.Color.accent : Theme.Color.track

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
                                AppText { text: card.modelData.name; font.bold: card.selected }
                                AppText { text: card.modelData.detail; color: Theme.Color.textDim; font.pixelSize: Theme.Style.font.bodySmall }
                            }
                        }
                    }
                }

                O.Pane {
                    Layout.fillWidth: true
                    bordered: true
                    title: "OmaEdu"
                    actions: [ O.Badge { text: qsTr("Later") } ]
                    AppText {
                        Layout.fillWidth: true
                        text: qsTr("Not connected. When the OmaEdu hub arrives, profiles, experience points and mastery move there, and the players above can be moved across or removed.")
                        color: Theme.Color.textDim
                        wrapMode: Text.WordWrap
                        elide: Text.ElideNone
                    }
                }

                ColumnLayout {
                    spacing: Theme.Style.spacing.md
                    Layout.fillWidth: true
                    O.SectionHeader { text: qsTr("About") }
                    AppText { text: qsTr("Where in the World %1").arg(app.version) }
                    AppText {
                        Layout.fillWidth: true
                        text: qsTr("Map data from Natural Earth. Country facts from mledoze/countries (ODbL). Flags from flag-icons (MIT). Satellite imagery from NASA Blue Marble. Interface from Omarchy UI.")
                        color: Theme.Color.textDim
                        font.pixelSize: Theme.Style.font.bodySmall
                        wrapMode: Text.WordWrap
                        elide: Text.ElideNone
                    }
                    Row {
                        spacing: Theme.Style.spacing.md
                        Layout.topMargin: Theme.Style.spacing.md
                        AppText { text: qsTr("Made with"); color: Theme.Color.textDim }
                        AppText { text: "♥"; color: Theme.Color.urgent; Accessible.name: qsTr("love") }
                        AppText {
                            text: "think3.co"
                            color: Theme.Color.accent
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
