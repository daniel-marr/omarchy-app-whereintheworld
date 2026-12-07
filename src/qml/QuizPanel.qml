import QtQuick
import QtQuick.Layouts
import "icons.js" as Icons

// The one panel on screen during a quiz: what to find, how it went, a hint
// when Soft allows one, and three counters.
SurfacePanel {
    id: panel
    clip: true
    property var quiz
    signal quit()

    readonly property string kind: quiz ? quiz.prompt : ""
    implicitHeight: body.implicitHeight + theme.space * 10

    ColumnLayout {
        id: body
        anchors.fill: parent
        anchors.margins: theme.space * 5
        spacing: theme.space * 4.5

        RowLayout {
            Layout.fillWidth: true
            AppText {
                Layout.fillWidth: true
                text: quiz ? qsTr("%1, %2").arg(app.regionName(quiz.region)).arg(quiz.hard ? qsTr("hard") : qsTr("soft")) : ""
                color: theme.muted
                font.pixelSize: theme.fontSmall
            }
            AppText {
                text: quiz ? app.formatDuration(quiz.elapsedMs) : ""
                color: theme.muted
                font.pixelSize: theme.fontSmall
                font.features: { "tnum": 1 }
            }
        }

        ColumnLayout {
            spacing: theme.space * 1.5
            Layout.fillWidth: true

            SectionLabel {
                text: {
                    switch (panel.kind) {
                    case "capital": return qsTr("Find the country whose capital is")
                    case "flag": return qsTr("Find the country with this flag")
                    case "currency-find": return qsTr("Find a country that uses the")
                    case "currency-pick": return qsTr("Which currency is used in")
                    default: return qsTr("Find")
                    }
                }
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                elide: Text.ElideNone
            }
            FlagImage {
                visible: panel.kind === "flag"
                source: quiz && panel.kind === "flag" ? quiz.promptFlag : ""
                flagWidth: Math.min(body.width, theme.fontBody * 12)
            }
            RowLayout {
                visible: panel.kind !== "flag"
                spacing: theme.space * 3
                Layout.fillWidth: true
                FlagImage {
                    visible: panel.kind === "currency-pick"
                    source: quiz && panel.kind === "currency-pick" ? quiz.promptFlag : ""
                    flagWidth: theme.fontBody * 2.6
                }
                AppText {
                    Layout.fillWidth: true
                    text: quiz ? quiz.promptText : ""
                    font.pixelSize: panel.kind === "currency-find" ? theme.fontDisplay : Math.round(theme.fontDisplayLarge * 1.2)
                    font.weight: Font.Bold
                    wrapMode: Text.WordWrap
                    elide: Text.ElideNone
                    lineHeight: 1.05
                }
            }
        }

        // Name the currency: four answers, 1 to 4 on the keyboard.
        ColumnLayout {
            visible: panel.kind === "currency-pick"
            spacing: theme.space * 2
            Layout.fillWidth: true
            Repeater {
                model: quiz && panel.kind === "currency-pick" ? quiz.choices : []
                delegate: ActionButton {
                    required property string modelData
                    required property int index
                    Layout.fillWidth: true
                    alignLeft: true
                    text: modelData
                    key: String(index + 1)
                    color: index === quiz.revealChoice ? Qt.tint(theme.panel, Qt.alpha(theme.accent, 0.35))
                         : index === quiz.wrongChoice ? theme.wrong
                         : hovered ? theme.hoverFill : theme.controlFill
                    textColor: index === quiz.wrongChoice ? "white" : theme.foreground
                    onClicked: quiz.choose(index)
                }
            }
        }

        // Feedback: a plain swatch of the map's answer colour and a sentence.
        RowLayout {
            visible: quiz && quiz.feedback !== ""
            spacing: theme.space * 2.5
            Layout.fillWidth: true
            Rectangle {
                width: theme.fontBody * 0.9
                height: width
                radius: Math.min(3, theme.radiusSmall)
                color: quiz && quiz.feedback === "right" ? theme.right : theme.wrong
                Layout.alignment: Qt.AlignTop
                Layout.topMargin: 3
            }
            AppText {
                Layout.fillWidth: true
                text: quiz ? quiz.feedbackText : ""
                wrapMode: Text.WordWrap
                elide: Text.ElideNone
            }
        }

        ColumnLayout {
            visible: quiz && !quiz.hard
            spacing: theme.space * 2
            Layout.fillWidth: true
            ActionButton {
                Layout.fillWidth: true
                visible: quiz && !quiz.hintShown
                icon: Icons.bulb
                text: qsTr("Hint")
                key: "H"
                onClicked: quiz.showHint()
            }
            AppText {
                visible: quiz && quiz.hintShown
                Layout.fillWidth: true
                text: quiz ? quiz.hint : ""
                color: theme.muted
                wrapMode: Text.WordWrap
                elide: Text.ElideNone
                lineHeight: 1.3
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: theme.divider
        }

        GridLayout {
            columns: 3
            columnSpacing: theme.space * 3
            Layout.fillWidth: true

            component Counter: ColumnLayout {
                id: counter
                property string value
                property string label
                property string suffix
                spacing: 0
                Layout.fillWidth: true
                Row {
                    AppText {
                        id: big
                        text: counter.value
                        font.pixelSize: theme.fontDisplay
                        font.weight: Font.Bold
                        font.features: { "tnum": 1 }
                    }
                    AppText {
                        text: counter.suffix
                        color: theme.muted
                        anchors.baseline: big.baseline
                    }
                }
                AppText { text: counter.label; color: theme.muted; font.pixelSize: theme.fontSmall }
            }

            Counter {
                value: quiz ? String(quiz.index + (quiz.feedback === "right" ? 1 : 0)) : "0"
                suffix: quiz ? " / " + quiz.total : ""
                label: qsTr("Found")
            }
            Counter { value: quiz ? String(quiz.firstTry) : "0"; label: qsTr("First try") }
            Counter { value: quiz ? String(quiz.streak) : "0"; label: qsTr("Streak") }
        }

        ActionButton {
            Layout.fillWidth: true
            variant: "ghost"
            text: qsTr("Quit quiz")
            key: "Esc"
            onClicked: panel.quit()
        }
    }
}
