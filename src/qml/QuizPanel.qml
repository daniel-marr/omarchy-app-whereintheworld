import QtQuick
import QtQuick.Layouts
import Omarchy.Theme as Theme
import Omarchy.Ui as O
import WhereInTheWorld

// The one panel on screen during a quiz: what to find, how it went, a hint
// when Soft allows one, and three counters.
O.Card {
    id: panel
    clip: true
    property var quiz
    signal quit()

    readonly property string kind: quiz ? quiz.prompt : ""
    spacing: Theme.Style.spacing.xxxl

    RowLayout {
        Layout.fillWidth: true
        AppText {
            Layout.fillWidth: true
            text: quiz ? qsTr("%1, %2").arg(app.regionName(quiz.region)).arg(quiz.hard ? qsTr("hard") : qsTr("soft")) : ""
            color: Theme.Color.textDim
            font.pixelSize: Theme.Style.font.bodySmall
        }
        AppText {
            text: quiz ? app.formatDuration(quiz.elapsedMs) : ""
            color: Theme.Color.textDim
            font.pixelSize: Theme.Style.font.bodySmall
            font.features: { "tnum": 1 }
        }
    }

    ColumnLayout {
        spacing: Theme.Style.spacing.md
        Layout.fillWidth: true

        O.SectionHeader {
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
        }
        FlagImage {
            visible: panel.kind === "flag"
            source: quiz && panel.kind === "flag" ? quiz.promptFlag : ""
            flagWidth: Math.min(panel.width - Theme.Style.spacing.panelPadding * 2, Theme.Style.font.body * 12)
        }
        RowLayout {
            visible: panel.kind !== "flag"
            spacing: Theme.Style.spacing.xl
            Layout.fillWidth: true
            FlagImage {
                visible: panel.kind === "currency-pick"
                source: quiz && panel.kind === "currency-pick" ? quiz.promptFlag : ""
                flagWidth: Theme.Style.font.body * 2.6
            }
            FittedTitle {
                text: quiz ? quiz.promptText : ""
                fullSize: panel.kind === "currency-find" ? Theme.Style.font.display : Math.round(Theme.Style.font.displayLarge * 1.2)
                lineHeight: 1.05
            }
        }
    }

    // Name the currency: four answers, 1 to 4 on the keyboard.
    ColumnLayout {
        visible: panel.kind === "currency-pick"
        spacing: Theme.Style.spacing.md
        Layout.fillWidth: true
        Repeater {
            model: quiz && panel.kind === "currency-pick" ? quiz.choices : []
            delegate: O.Button {
                required property string modelData
                required property int index
                Layout.fillWidth: true
                leftAlign: true
                bordered: true
                text: index + 1 + "  " + modelData
                // The right answer is revealed in the accent, a wrong pick in
                // the theme's urgent colour.
                selected: index === quiz.revealChoice
                foreground: index === quiz.wrongChoice ? Theme.Color.urgent : Theme.Color.foreground
                background: index === quiz.wrongChoice ? Theme.Util.alpha(Theme.Color.urgent, 0.18) : "transparent"
                onClicked: quiz.choose(index)
            }
        }
    }

    // Feedback: a plain swatch of the map's answer colour and a sentence.
    RowLayout {
        visible: quiz && quiz.feedback !== ""
        spacing: Theme.Style.spacing.lg
        Layout.fillWidth: true
        Rectangle {
            width: Theme.Style.font.body * 0.9
            height: width
            radius: Math.min(width / 2, Theme.Style.cornerRadius)
            color: quiz && quiz.feedback === "right" ? MapPalette.right : MapPalette.wrong
            Layout.alignment: Qt.AlignTop
            Layout.topMargin: Theme.Style.spacing.xs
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
        spacing: Theme.Style.spacing.md
        Layout.fillWidth: true
        O.Button {
            Layout.fillWidth: true
            visible: quiz && !quiz.hintShown
            bordered: true
            iconText: "\u{F0336}"
            text: qsTr("Hint")
            tooltipText: qsTr("Hint (H)")
            onClicked: quiz.showHint()
        }
        AppText {
            visible: quiz && quiz.hintShown
            Layout.fillWidth: true
            text: quiz ? quiz.hint : ""
            color: Theme.Color.textDim
            wrapMode: Text.WordWrap
            elide: Text.ElideNone
        }
    }

    O.Separator { Layout.fillWidth: true }

    GridLayout {
        columns: 3
        columnSpacing: Theme.Style.spacing.xl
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
                    font.pixelSize: Theme.Style.font.display
                    font.bold: true
                    font.features: { "tnum": 1 }
                }
                AppText {
                    text: counter.suffix
                    color: Theme.Color.textDim
                    anchors.baseline: big.baseline
                }
            }
            AppText { text: counter.label; color: Theme.Color.textDim; font.pixelSize: Theme.Style.font.bodySmall }
        }

        Counter {
            // The answer just given counts before the next question comes;
            // after the last one the index has already reached the total.
            value: quiz ? String(Math.min(quiz.total, quiz.index + (quiz.feedback === "right" ? 1 : 0))) : "0"
            suffix: quiz ? " / " + quiz.total : ""
            label: qsTr("Found")
        }
        Counter { value: quiz ? String(quiz.firstTry) : "0"; label: qsTr("First try") }
        Counter { value: quiz ? String(quiz.streak) : "0"; label: qsTr("Streak") }
    }

    O.Button {
        Layout.fillWidth: true
        text: qsTr("Quit quiz")
        tooltipText: qsTr("Quit (Esc)")
        onClicked: panel.quit()
    }
}
