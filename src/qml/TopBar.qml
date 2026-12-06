import QtQuick
import QtQuick.Layouts
import "icons.js" as Icons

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

    height: Math.round(theme.fontBody * 3.5)
    color: theme.background

    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: theme.divider
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: theme.space * 4
        anchors.rightMargin: theme.space * 3
        spacing: theme.space * 3

        Row {
            spacing: theme.space * 2
            Icon {
                path: Icons.globe
                color: theme.accent
                size: theme.fontBody + 6
                anchors.verticalCenter: parent.verticalCenter
            }
            AppText {
                visible: !bar.compact
                text: qsTr("Where in the World")
                font.weight: Font.DemiBold
                anchors.verticalCenter: parent.verticalCenter
            }
        }

        Row {
            spacing: theme.space
            Repeater {
                model: [
                    { key: "explore", label: qsTr("Explore") },
                    { key: "quiz", label: qsTr("Quiz") },
                    { key: "history", label: qsTr("History") }
                ]
                delegate: ActionButton {
                    required property var modelData
                    variant: "ghost"
                    text: modelData.label
                    active: bar.page === modelData.key || (modelData.key === "quiz" && bar.page === "results")
                    implicitHeight: Math.round(theme.fontBody * 2.3)
                    onClicked: bar.navigate(modelData.key)
                }
            }
        }

        Item { Layout.fillWidth: true }

        SearchField {
            id: search
            Layout.preferredWidth: bar.compact ? Math.max(140, bar.width * 0.24) : Math.min(380, bar.width * 0.28)
            onPicked: id => bar.searchPicked(id)
        }

        Item { Layout.fillWidth: true }

        SegmentSwitch {
            // Narrow windows switch with G or the card's button instead.
            visible: bar.page === "explore" && !bar.compact
            options: [{ key: "map", label: qsTr("Map") }, { key: "globe", label: qsTr("Globe") }]
            value: bar.view
            onPicked: key => { if (key !== bar.view) bar.toggleView() }
        }

        PlayerPicker {
            id: picker
            compact: bar.compact
            visible: players.list.length > 0
            onAddPlayer: bar.addPlayer()
        }

        SoundToggle {}

        IconButton {
            icon: Icons.sliders
            tip: qsTr("Settings")
            active: bar.page === "settings"
            onClicked: bar.navigate(bar.page === "settings" ? "explore" : "settings")
        }
    }
}
