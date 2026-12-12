import QtQuick
import QtQuick.Layouts

// Saved runs as rows: day, quiz, mode, time, score.
ColumnLayout {
    id: table
    property var runs: []
    property bool showQuiz: true
    spacing: 0

    component Row4: RowLayout {
        property bool header: false
        property bool strong: false
        property string day
        property string quiz
        property string mode
        property string time
        property string score
        Layout.fillWidth: true
        Layout.preferredHeight: Math.round(theme.fontBody * 2.7)
        spacing: theme.space * 3
        AppText {
            text: parent.day
            Layout.preferredWidth: theme.fontBody * 6
            color: parent.header ? theme.muted : theme.foreground
            font.pixelSize: parent.header ? theme.fontCaption : theme.fontBody
            font.weight: parent.strong ? Font.DemiBold : Font.Normal
            font.capitalization: parent.header ? Font.AllUppercase : Font.MixedCase
        }
        AppText {
            visible: table.showQuiz
            text: parent.quiz
            Layout.fillWidth: true
            color: parent.header ? theme.muted : theme.foreground
            font.pixelSize: parent.header ? theme.fontCaption : theme.fontBody
            font.capitalization: parent.header ? Font.AllUppercase : Font.MixedCase
        }
        AppText {
            text: parent.mode
            // A fixed width keeps the column straight. Two filling columns
            // would split the spare room by each row's text, so every row
            // would start Mode somewhere else.
            Layout.fillWidth: !table.showQuiz
            Layout.preferredWidth: table.showQuiz ? theme.fontBody * 11 : -1
            color: parent.header ? theme.muted : theme.foreground
            font.pixelSize: parent.header ? theme.fontCaption : theme.fontBody
            font.capitalization: parent.header ? Font.AllUppercase : Font.MixedCase
        }
        AppText {
            text: parent.time
            Layout.preferredWidth: theme.fontBody * 4
            color: parent.header ? theme.muted : theme.foreground
            font.pixelSize: parent.header ? theme.fontCaption : theme.fontBody
            font.capitalization: parent.header ? Font.AllUppercase : Font.MixedCase
            font.features: { "tnum": 1 }
        }
        AppText {
            text: parent.score
            Layout.preferredWidth: theme.fontBody * 4
            horizontalAlignment: Text.AlignRight
            color: parent.header ? theme.muted : theme.foreground
            font.pixelSize: parent.header ? theme.fontCaption : theme.fontBody
            font.weight: parent.strong ? Font.DemiBold : Font.Normal
            font.capitalization: parent.header ? Font.AllUppercase : Font.MixedCase
            font.features: { "tnum": 1 }
        }
    }

    Row4 {
        header: true
        day: qsTr("Date")
        quiz: qsTr("Quiz")
        mode: qsTr("Mode")
        time: qsTr("Time")
        score: qsTr("Score")
    }
    Repeater {
        model: table.runs
        delegate: ColumnLayout {
            required property var modelData
            required property int index
            spacing: 0
            Layout.fillWidth: true
            Rectangle { Layout.fillWidth: true; height: 1; color: theme.divider }
            Row4 {
                strong: index === 0
                day: modelData.day
                quiz: qsTr("%1, %2").arg(modelData.regionName).arg(modelData.promptName.toLowerCase())
                mode: modelData.practice ? qsTr("Practice") : modelData.mode
                time: modelData.duration
                score: qsTr("%1%").arg(modelData.percent)
            }
        }
    }
    AppText {
        visible: !table.runs.length
        text: qsTr("No runs yet.")
        color: theme.muted
        Layout.topMargin: theme.space * 3
    }
}
