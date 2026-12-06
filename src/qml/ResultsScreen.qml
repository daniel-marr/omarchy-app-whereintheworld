import QtQuick
import QtQuick.Layouts
import "icons.js" as Icons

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
            width: parent.width - theme.space * 20
            columns: screen.width < 1000 ? 1 : 2
            columnSpacing: theme.space * 8
            rowSpacing: theme.space * 8

            ColumnLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                spacing: theme.space * 6

                ColumnLayout {
                    spacing: theme.space * 1.5
                    AppText { text: screen.result.title || ""; color: theme.muted }
                    RowLayout {
                        spacing: theme.space * 4
                        AppText {
                            text: qsTr("%1%").arg(screen.result.percent || 0)
                            font.pixelSize: Math.round(theme.fontDisplayLarge * 2.6)
                            font.weight: Font.Bold
                            font.letterSpacing: -1
                        }
                        Rectangle {
                            visible: !!screen.result.personalBest
                            implicitWidth: best.implicitWidth + theme.space * 5
                            implicitHeight: best.implicitHeight + theme.space * 2
                            radius: theme.radius
                            color: theme.selectedFill
                            Row {
                                id: best
                                anchors.centerIn: parent
                                spacing: theme.space * 1.5
                                Icon { path: Icons.arrowUp; size: theme.fontBody; color: theme.right; stroke: 2.6; anchors.verticalCenter: parent.verticalCenter }
                                AppText { text: qsTr("Personal best"); color: theme.right; font.weight: Font.DemiBold; anchors.verticalCenter: parent.verticalCenter }
                            }
                        }
                    }
                    AppText {
                        text: qsTr("%1 of %2 right first time").arg(screen.result.score || 0).arg(screen.result.total || 0)
                        font.pixelSize: theme.fontTitle
                    }
                    AppText {
                        visible: !!screen.result.practice
                        text: qsTr("Practice run. It is saved, but not counted in your trend.")
                        color: theme.muted
                    }
                    AppText {
                        visible: !screen.result.saved && !screen.result.practice
                        text: qsTr("This run wasn't saved.")
                        color: theme.muted
                    }
                }

                GridLayout {
                    columns: 3
                    columnSpacing: theme.space * 3
                    Layout.fillWidth: true
                    Repeater {
                        model: [
                            { value: screen.result.duration || "0:00", label: qsTr("Time") },
                            { value: String(screen.result.bestStreak || 0), label: qsTr("Best streak") },
                            { value: String(screen.result.hintsUsed || 0), label: qsTr("Hints used") }
                        ]
                        delegate: SurfacePanel {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: stat.implicitHeight + theme.space * 7
                            ColumnLayout {
                                id: stat
                                anchors.fill: parent
                                anchors.margins: theme.space * 3.5
                                spacing: 2
                                AppText { text: modelData.value; font.pixelSize: theme.fontDisplay; font.weight: Font.Bold }
                                AppText { text: modelData.label; color: theme.muted; font.pixelSize: theme.fontSmall }
                            }
                        }
                    }
                }

                ColumnLayout {
                    spacing: theme.space * 2.5
                    Layout.fillWidth: true
                    SectionLabel { text: screen.missed.length ? qsTr("Worth another look") : qsTr("Nothing missed") }
                    AppText {
                        visible: !screen.missed.length
                        text: qsTr("Every answer was right first time.")
                        color: theme.muted
                    }
                    GridLayout {
                        columns: 2
                        columnSpacing: theme.space * 2
                        rowSpacing: theme.space * 2
                        Layout.fillWidth: true
                        Repeater {
                            model: screen.missed.slice(0, 12)
                            delegate: Rectangle {
                                required property var modelData
                                Layout.fillWidth: true
                                implicitHeight: Math.round(theme.fontBody * 2.7)
                                radius: theme.radius
                                color: "transparent"
                                border.width: 1
                                border.color: theme.divider
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: theme.space * 3
                                    anchors.rightMargin: theme.space * 3
                                    spacing: theme.space * 2.5
                                    FlagImage { visible: modelData.flag !== ""; source: modelData.flag; flagWidth: theme.fontBody * 1.8 }
                                    AppText { text: modelData.name; Layout.fillWidth: true }
                                    AppText {
                                        text: modelData.misses > 0 ? qsTr("%n misses", "", modelData.misses) : qsTr("revealed")
                                        color: theme.muted
                                        font.pixelSize: theme.fontSmall
                                    }
                                }
                            }
                        }
                    }
                    AppText {
                        visible: screen.missed.length > 12
                        text: qsTr("and %n more", "", screen.missed.length - 12)
                        color: theme.muted
                    }
                }

                Flow {
                    Layout.fillWidth: true
                    spacing: theme.space * 2.5
                    ActionButton {
                        visible: screen.missed.length > 0
                        variant: "primary"
                        text: qsTr("Practise these %n", "", screen.missed.length)
                        key: "Space"
                        onClicked: screen.practise()
                    }
                    ActionButton {
                        variant: screen.missed.length ? "secondary" : "primary"
                        text: qsTr("Play again")
                        key: screen.missed.length ? "R" : "Space"
                        onClicked: screen.again()
                    }
                    ActionButton { text: qsTr("Back to the map"); key: "Esc"; onClicked: screen.back() }
                }
            }

            SurfacePanel {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                implicitHeight: side.implicitHeight + theme.space * 12

                ColumnLayout {
                    id: side
                    anchors.fill: parent
                    anchors.margins: theme.space * 6
                    spacing: theme.space * 5

                    RowLayout {
                        Layout.fillWidth: true
                        AppText {
                            Layout.fillWidth: true
                            text: qsTr("%1 on %2, %3").arg(players.currentName).arg(app.regionName(screen.result.region || ""))
                                      .arg(app.promptName(screen.result.prompt || "").toLowerCase())
                            font.pixelSize: theme.fontTitle
                            font.weight: Font.DemiBold
                        }
                        AppText {
                            text: qsTr("Last %n runs", "", screen.trend.length)
                            visible: screen.trend.length > 1
                            color: theme.muted
                            font.pixelSize: theme.fontSmall
                        }
                    }
                    TrendChart { Layout.fillWidth: true; values: screen.trend }
                    RunTable { Layout.fillWidth: true; runs: screen.runs.slice(0, 6); showQuiz: false }
                }
            }
        }
    }
}
