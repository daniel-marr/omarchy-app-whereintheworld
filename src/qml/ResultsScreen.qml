import QtQuick
import QtQuick.Layouts
import Omarchy.Theme as Theme
import Omarchy.Ui as O
import WhereInTheWorld

// After a quiz: the score, what went wrong, one key to practise it, and how
// this compares with the player's earlier runs of the same quiz.
Rectangle {
    id: screen
    property var result: app.result
    signal practise()
    signal again()
    signal back()

    readonly property var missed: result.missed || []
    readonly property var trend: visible && result.region ? app.trend(players.currentId, result.region, result.prompt) : []
    readonly property var runs: visible && result.region ? app.history(players.currentId, result.region, result.prompt) : []

    color: Theme.Color.background

    O.ScrollArea {
        anchors.fill: parent
        anchors.margins: Theme.Style.spacing.huge * 2
        maxHeight: height

        GridLayout {
            id: grid
            width: parent.width - Theme.Style.spacing.huge
            columns: screen.width < 1000 ? 1 : 2
            columnSpacing: Theme.Style.space(32)
            rowSpacing: Theme.Style.space(32)

            ColumnLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                spacing: Theme.Style.spacing.panelGap * 1.5

                ColumnLayout {
                    spacing: Theme.Style.spacing.xs
                    AppText { text: screen.result.title || ""; color: Theme.Color.textDim }
                    RowLayout {
                        spacing: Theme.Style.spacing.xxxl
                        AppText {
                            text: qsTr("%1%").arg(screen.result.percent || 0)
                            font.pixelSize: Math.round(Theme.Style.font.displayLarge * 2.6)
                            font.bold: true
                            font.letterSpacing: -1
                        }
                        O.Badge {
                            visible: !!screen.result.personalBest
                            tone: "success"
                            text: "\u{F005D}  " + qsTr("Personal best")
                        }
                    }
                    AppText {
                        text: qsTr("%1 of %2 right first time").arg(screen.result.score || 0).arg(screen.result.total || 0)
                        font.pixelSize: Theme.Style.font.title
                    }
                    AppText {
                        visible: !!screen.result.practice
                        text: qsTr("Practice run. It is saved, but not counted in your trend.")
                        color: Theme.Color.textDim
                    }
                    AppText {
                        visible: !screen.result.saved && !screen.result.practice
                        text: qsTr("This run wasn't saved.")
                        color: Theme.Color.textDim
                    }
                }

                GridLayout {
                    columns: 3
                    columnSpacing: Theme.Style.spacing.xl
                    Layout.fillWidth: true
                    Repeater {
                        model: [
                            { value: screen.result.duration || "0:00", label: qsTr("Time") },
                            { value: String(screen.result.bestStreak || 0), label: qsTr("Best streak") },
                            { value: String(screen.result.hintsUsed || 0), label: qsTr("Hints used") }
                        ]
                        delegate: O.Pane {
                            required property var modelData
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            bordered: true
                            contentPadding: Theme.Style.spacing.xxxl
                            spacing: Theme.Style.spacing.xxs
                            AppText { text: modelData.value; font.pixelSize: Theme.Style.font.display; font.bold: true }
                            AppText { text: modelData.label; color: Theme.Color.textDim; font.pixelSize: Theme.Style.font.bodySmall }
                        }
                    }
                }

                ColumnLayout {
                    spacing: Theme.Style.spacing.lg
                    Layout.fillWidth: true
                    O.SectionHeader { text: screen.missed.length ? qsTr("Worth another look") : qsTr("Nothing missed") }
                    AppText {
                        visible: !screen.missed.length
                        text: qsTr("Every answer was right first time.")
                        color: Theme.Color.textDim
                    }
                    GridLayout {
                        columns: 2
                        columnSpacing: Theme.Style.spacing.md
                        rowSpacing: Theme.Style.spacing.md
                        Layout.fillWidth: true
                        Repeater {
                            model: screen.missed.slice(0, 12)
                            delegate: O.ListRow {
                                required property var modelData
                                Layout.fillWidth: true
                                Layout.preferredWidth: 1
                                title: modelData.name
                                value: modelData.misses > 0 ? qsTr("%n misses", "", modelData.misses) : qsTr("revealed")
                                leading: Component {
                                    FlagImage { visible: modelData.flag !== ""; source: modelData.flag; flagWidth: Theme.Style.font.body * 1.8 }
                                }
                            }
                        }
                    }
                    AppText {
                        visible: screen.missed.length > 12
                        text: qsTr("and %n more", "", screen.missed.length - 12)
                        color: Theme.Color.textDim
                    }
                }

                Flow {
                    Layout.fillWidth: true
                    spacing: Theme.Style.spacing.lg
                    O.Button {
                        visible: screen.missed.length > 0
                        bordered: true
                        selected: true
                        text: qsTr("Practise these %n", "", screen.missed.length)
                        tooltipText: qsTr("Practise (Space)")
                        onClicked: screen.practise()
                    }
                    O.Button {
                        bordered: true
                        selected: !screen.missed.length
                        text: qsTr("Play again")
                        tooltipText: screen.missed.length ? qsTr("Play again (R)") : qsTr("Play again (Space)")
                        onClicked: screen.again()
                    }
                    O.Button { bordered: true; text: qsTr("Back to the map"); tooltipText: qsTr("Back (Esc)"); onClicked: screen.back() }
                }
            }

            O.Pane {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                bordered: true
                spacing: Theme.Style.spacing.huge

                RowLayout {
                    Layout.fillWidth: true
                    AppText {
                        Layout.fillWidth: true
                        text: qsTr("%1 on %2, %3").arg(players.currentName).arg(app.regionName(screen.result.region || ""))
                                  .arg(app.promptName(screen.result.prompt || "").toLowerCase())
                        font.pixelSize: Theme.Style.font.title
                        font.bold: true
                    }
                    AppText {
                        text: qsTr("Last %n runs", "", screen.trend.length)
                        visible: screen.trend.length > 1
                        color: Theme.Color.textDim
                        font.pixelSize: Theme.Style.font.bodySmall
                    }
                }
                TrendChart { Layout.fillWidth: true; values: screen.trend }
                RunTable { Layout.fillWidth: true; runs: screen.runs.slice(0, 6); showQuiz: false }
            }
        }
    }
}
