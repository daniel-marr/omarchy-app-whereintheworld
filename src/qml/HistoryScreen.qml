import QtQuick
import QtQuick.Layouts
import Omarchy.Theme as Theme
import Omarchy.Ui as O

// Every saved run for the current player, filtered by region and quiz.
Rectangle {
    id: screen
    property string region: ""
    property string prompt: ""
    readonly property var runs: visible && app.namesRevision >= 0 ? app.history(players.currentId, region, prompt) : []
    readonly property var trend: visible && region !== "" && prompt !== "" ? app.trend(players.currentId, region, prompt) : []

    color: Theme.Color.background

    O.ScrollArea {
        anchors.fill: parent
        anchors.margins: Theme.Style.spacing.huge * 2
        maxHeight: height

        ColumnLayout {
            id: body
            width: Math.min(parent.width - Theme.Style.spacing.huge, 1100)
            spacing: Theme.Style.spacing.panelGap * 1.5

            RowLayout {
                spacing: Theme.Style.spacing.xl
                PlayerBadge { name: players.currentName; colour: players.currentColour; size: Theme.Style.font.display * 1.4 }
                O.Heading { level: "display"; text: qsTr("%1's history").arg(players.currentName) }
            }

            ColumnLayout {
                spacing: Theme.Style.spacing.md
                Layout.fillWidth: true
                O.SectionHeader { text: qsTr("Region") }
                Flow {
                    Layout.fillWidth: true
                    spacing: Theme.Style.spacing.md
                    O.Button { bordered: true; text: qsTr("All"); selected: screen.region === ""; onClicked: screen.region = "" }
                    Repeater {
                        model: app.regions()
                        delegate: O.Button {
                            required property var modelData
                            bordered: true
                            text: modelData.name
                            selected: screen.region === modelData.key
                            onClicked: {
                                screen.region = modelData.key
                                if (modelData.key === "water")
                                    screen.prompt = "water"
                                else if (screen.prompt === "water")
                                    screen.prompt = ""
                            }
                        }
                    }
                }
            }

            ColumnLayout {
                spacing: Theme.Style.spacing.md
                Layout.fillWidth: true
                visible: screen.region !== "water"
                O.SectionHeader { text: qsTr("Quiz") }
                Flow {
                    Layout.fillWidth: true
                    spacing: Theme.Style.spacing.md
                    O.Button { bordered: true; text: qsTr("All"); selected: screen.prompt === ""; onClicked: screen.prompt = "" }
                    Repeater {
                        model: ["country", "capital", "flag", "currency-find", "currency-pick"]
                        delegate: O.Button {
                            required property string modelData
                            bordered: true
                            text: app.promptName(modelData)
                            selected: screen.prompt === modelData
                            onClicked: screen.prompt = modelData
                        }
                    }
                }
            }

            O.Pane {
                visible: screen.region !== "" && screen.prompt !== ""
                Layout.fillWidth: true
                bordered: true
                title: qsTr("Trend")
                TrendChart { Layout.fillWidth: true; values: screen.trend }
            }
            AppText {
                visible: screen.region === "" || screen.prompt === ""
                text: qsTr("Pick a region and a quiz to see the trend.")
                color: Theme.Color.textDim
            }

            RunTable { Layout.fillWidth: true; runs: screen.runs }
        }
    }
}
