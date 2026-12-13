import QtQuick
import QtQuick.Layouts
import Omarchy.Theme as Theme
import Omarchy.Ui as O

// Saved runs as rows: day, quiz, mode, time, score. The kit's Table, with the
// latest run marked as its selected row.
ColumnLayout {
    id: table
    property var runs: []
    property bool showQuiz: true
    spacing: 0

    O.Table {
        Layout.fillWidth: true
        visible: table.runs.length > 0
        selectedRow: 0
        columns: {
            const cols = [{ title: qsTr("Date"), width: Theme.Style.space(80) }]
            if (table.showQuiz)
                cols.push({ title: qsTr("Quiz") })
            cols.push({ title: qsTr("Mode"), width: table.showQuiz ? Theme.Style.space(110) : undefined })
            cols.push({ title: qsTr("Time"), width: Theme.Style.space(56) })
            cols.push({ title: qsTr("Score"), width: Theme.Style.space(56), align: "right" })
            return cols
        }
        rows: table.runs.map(run => {
            const cells = [run.day]
            if (table.showQuiz)
                cells.push(qsTr("%1, %2").arg(run.regionName).arg(run.promptName.toLowerCase()))
            cells.push(run.practice ? qsTr("Practice") : run.mode)
            cells.push(run.duration)
            cells.push(qsTr("%1%").arg(run.percent))
            return cells
        })
    }
    AppText {
        visible: !table.runs.length
        text: qsTr("No runs yet.")
        color: Theme.Color.textDim
    }
}
