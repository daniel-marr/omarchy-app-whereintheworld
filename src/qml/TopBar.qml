import QtQuick
import QtQuick.Layouts
import Omarchy.Theme as Theme
import Omarchy.Ui as O

// The app's one bar: the name, the three pages, search, the map style, the
// player, sound and Settings. Kit controls on a track rule, as the Toolbar draws it.
Rectangle {
    id: bar
    property string page
    property string view
    property alias search: search
    property alias picker: picker
    signal navigate(string page)
    signal toggleView()
    signal searchPicked(string id)
    signal addPlayer()

    readonly property bool compact: width < 1000
    readonly property var pages: ["explore", "quiz", "history"]
    readonly property int pageIndex: pages.indexOf(page === "results" ? "quiz" : page)

    height: Theme.Style.space(44)
    color: Theme.Color.background

    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: Theme.Style.spacing.hairline
        color: Theme.Color.track
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: Theme.Style.spacing.xxxl
        anchors.rightMargin: Theme.Style.spacing.xl
        spacing: Theme.Style.spacing.xxl

        Row {
            spacing: Theme.Style.spacing.lg
            Text {
                text: "\u{F01E7}"
                color: Theme.Color.accent
                font.family: Theme.Style.font.family
                font.pixelSize: Theme.Style.font.iconLarge
                anchors.verticalCenter: parent.verticalCenter
            }
            AppText {
                visible: !bar.compact
                text: qsTr("Where in the World")
                font.bold: true
                anchors.verticalCenter: parent.verticalCenter
            }
        }

        O.Tabs {
            id: tabs
            model: [qsTr("Explore"), qsTr("Quiz"), qsTr("History")]
            currentIndex: bar.pageIndex
            // Tabs assigns currentIndex itself when one is picked. Quiz opens a
            // sheet over Explore rather than changing page, so the selection
            // is handed back to the page every time; otherwise Quiz would stay
            // selected after the sheet is cancelled and could not be picked again.
            onActivated: index => {
                bar.navigate(bar.pages[index])
                tabs.currentIndex = Qt.binding(() => bar.pageIndex)
            }
        }

        Item { Layout.fillWidth: true }

        SearchField {
            id: search
            Layout.preferredWidth: bar.compact ? Math.max(140, bar.width * 0.24) : Math.min(380, bar.width * 0.28)
            onPicked: id => bar.searchPicked(id)
        }

        Item { Layout.fillWidth: true }

        O.ButtonGroup {
            // Narrow windows switch with G or the card's button instead.
            visible: bar.page === "explore" && !bar.compact
            focusable: false
            options: [{ value: "map", label: qsTr("Map") }, { value: "globe", label: qsTr("Globe") }]
            value: bar.view
            onChanged: value => { if (value !== bar.view) bar.toggleView() }
        }

        PlayerPicker {
            id: picker
            compact: bar.compact
            visible: players.list.length > 0
            onAddPlayer: bar.addPlayer()
        }

        O.IconButton {
            enabled: sound.available
            iconText: settings.sound && sound.available ? "\u{F057E}" : "\u{F0581}"
            tooltipText: !sound.available ? sound.problem : settings.sound ? qsTr("Sound on (M)") : qsTr("Sound off (M)")
            onClicked: settings.toggleSound()
        }

        O.IconButton {
            iconText: "\u{F0493}"
            tooltipText: qsTr("Settings")
            bordered: bar.page === "settings"
            onClicked: bar.navigate(bar.page === "settings" ? "explore" : "settings")
        }
    }
}
