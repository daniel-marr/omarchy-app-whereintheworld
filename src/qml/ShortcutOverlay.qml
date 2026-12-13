import QtQuick
import QtQuick.Layouts
import Omarchy.Theme as Theme
import Omarchy.Ui as O

// Every shortcut, on ?. The kit's ShortcutSheet on a Card, over a scrim.
Item {
    id: root
    signal closed()

    readonly property var groups: [
        { title: qsTr("Anywhere"), keys: [
            ["?", qsTr("Show or hide this list")],
            ["Q", qsTr("Quit")],
            ["M", qsTr("Sound on or off")],
            ["G", qsTr("Switch map and globe")],
            ["/", qsTr("Find a country, capital or sea")],
            ["Esc", qsTr("Close, go back or quit the quiz")]
        ] },
        { title: qsTr("Exploring"), keys: [
            ["Space", qsTr("Start a quiz")],
            ["1 – 8", qsTr("Pick a region")],
            ["L", qsTr("Names on or off")],
            ["+", qsTr("Zoom in")],
            ["-", qsTr("Zoom out")],
            ["0", qsTr("Reset the view")],
            ["← ↑ → ↓", qsTr("Pan the map or spin the globe")]
        ] },
        { title: qsTr("In a quiz"), keys: [
            [qsTr("Click"), qsTr("Answer on the map")],
            ["1 – 4", qsTr("Pick a currency")],
            ["H", qsTr("Hint, on Soft")]
        ] },
        { title: qsTr("Results"), keys: [
            ["Space", qsTr("Practise the ones you missed")],
            ["R", qsTr("Play the same quiz again")]
        ] }
    ]

    Rectangle {
        anchors.fill: parent
        color: Theme.Color.scrim
        MouseArea { anchors.fill: parent; onClicked: root.closed() }
    }

    // Clicks on the card don't fall through to the scrim.
    MouseArea { anchors.fill: card }

    O.Card {
        id: card
        anchors.centerIn: parent
        width: Math.min(820, root.width - Theme.Style.spacing.huge * 2)

        O.Heading { level: "display"; text: qsTr("Keyboard shortcuts"); Layout.fillWidth: true }

        O.ShortcutSheet {
            groups: root.groups
            columns: root.width < 760 ? 1 : 2
            Layout.fillWidth: true
        }
    }
}
