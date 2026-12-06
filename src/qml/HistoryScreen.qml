import QtQuick
import QtQuick.Layouts

// Every saved run for the current player, filtered by region and quiz.
Rectangle {
    id: screen
    property string region: ""
    property string prompt: ""
    readonly property var runs: visible && app.namesRevision >= 0 ? app.history(players.currentId, region, prompt) : []
    readonly property var trend: visible && region !== "" && prompt !== "" ? app.trend(players.currentId, region, prompt) : []

    color: theme.background

    Flickable {
        anchors.fill: parent
        contentHeight: body.implicitHeight + theme.space * 16
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ColumnLayout {
            id: body
            x: theme.space * 10
            y: theme.space * 8
            width: Math.min(parent.width - theme.space * 20, 1100)
            spacing: theme.space * 6

            RowLayout {
                spacing: theme.space * 3
                PlayerBadge { name: players.currentName; colour: players.currentColour; size: theme.fontDisplay * 1.4 }
                AppText {
                    text: qsTr("%1's history").arg(players.currentName)
                    font.pixelSize: theme.fontDisplay
                    font.weight: Font.Bold
                }
            }

            ColumnLayout {
                spacing: theme.space * 2
                SectionLabel { text: qsTr("Region") }
                Flow {
                    Layout.fillWidth: true
                    spacing: theme.space * 2
                    ActionButton { text: qsTr("All"); active: screen.region === ""; onClicked: screen.region = "" }
                    Repeater {
                        model: app.regions()
                        delegate: ActionButton {
                            required property var modelData
                            text: modelData.name
                            active: screen.region === modelData.key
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
                spacing: theme.space * 2
                visible: screen.region !== "water"
                SectionLabel { text: qsTr("Quiz") }
                Flow {
                    Layout.fillWidth: true
                    spacing: theme.space * 2
                    ActionButton { text: qsTr("All"); active: screen.prompt === ""; onClicked: screen.prompt = "" }
                    Repeater {
                        model: ["country", "capital", "flag", "currency-find", "currency-pick"]
                        delegate: ActionButton {
                            required property string modelData
                            text: app.promptName(modelData)
                            active: screen.prompt === modelData
                            onClicked: screen.prompt = modelData
                        }
                    }
                }
            }

            SurfacePanel {
                visible: screen.region !== "" && screen.prompt !== ""
                Layout.fillWidth: true
                implicitHeight: trendBody.implicitHeight + theme.space * 10
                ColumnLayout {
                    id: trendBody
                    anchors.fill: parent
                    anchors.margins: theme.space * 5
                    spacing: theme.space * 3
                    AppText { text: qsTr("Trend"); font.weight: Font.DemiBold }
                    TrendChart { Layout.fillWidth: true; values: screen.trend }
                }
            }
            AppText {
                visible: screen.region === "" || screen.prompt === ""
                text: qsTr("Pick a region and a quiz to see the trend.")
                color: theme.muted
            }

            RunTable { Layout.fillWidth: true; runs: screen.runs }
        }
    }
}
