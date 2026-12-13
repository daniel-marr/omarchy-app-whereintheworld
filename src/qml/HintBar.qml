import QtQuick
import Omarchy.Theme as Theme
import Omarchy.Ui as O

// The shortcuts that matter on this screen, along the bottom: kit Keycaps and
// dim labels over a track rule, like the Toolbar's rule at the top.
Rectangle {
    id: bar
    property var hints: []          // [{key, label}]
    property string trailing

    height: Theme.Style.font.body * 2 + Theme.Style.spacing.md * 2
    color: Theme.Color.background

    Rectangle {
        anchors.top: parent.top
        width: parent.width
        height: Theme.Style.spacing.hairline
        color: Theme.Color.track
    }

    Row {
        anchors.left: parent.left
        anchors.leftMargin: Theme.Style.spacing.xxxl
        anchors.verticalCenter: parent.verticalCenter
        spacing: Theme.Style.spacing.huge
        clip: true
        width: parent.width - trailingText.implicitWidth - Theme.Style.spacing.huge * 2

        Repeater {
            model: bar.hints
            delegate: Row {
                required property var modelData
                spacing: Theme.Style.spacing.md
                O.Keycap { key: modelData.key; anchors.verticalCenter: parent.verticalCenter }
                AppText {
                    text: modelData.label
                    color: Theme.Color.textDim
                    font.pixelSize: Theme.Style.font.bodySmall
                    anchors.verticalCenter: parent.verticalCenter
                }
            }
        }
    }

    AppText {
        id: trailingText
        anchors.right: parent.right
        anchors.rightMargin: Theme.Style.spacing.xxxl
        anchors.verticalCenter: parent.verticalCenter
        text: bar.trailing
        color: Theme.Color.textDim
        font.pixelSize: Theme.Style.font.bodySmall
    }
}
