import QtQuick
import QtQuick.Layouts
import Omarchy.Theme as Theme
import Omarchy.Ui as O

// New quiz: who, where, what to find, how much help, map or globe. Every
// choice starts from the last quiz played, so Enter replays it.
Item {
    id: sheet
    property string region: "world"
    property string prompt: "country"
    property bool hard: false
    property bool sticky: true
    property string view: "map"
    signal start(var config)
    signal cancel()
    signal addPlayer()

    readonly property bool currency: prompt === "currency-find" || prompt === "currency-pick"
    readonly property int count: app.poolSize(region, region === "water" ? "water" : prompt)

    function open(presetRegion) {
        region = presetRegion || settings.region
        prompt = settings.prompt
        hard = settings.hard
        sticky = settings.sticky
        view = settings.view
        visible = true
        panel.forceActiveFocus()
    }
    function begin() {
        start({ region: region, prompt: region === "water" ? "water" : prompt, hard: hard, sticky: sticky, view: view })
    }

    visible: false

    Rectangle {
        anchors.fill: parent
        color: Theme.Color.scrim
        MouseArea { anchors.fill: parent; onClicked: sheet.cancel() }
    }

    // Clicks on the card don't fall through to the scrim.
    MouseArea { anchors.fill: panel }

    O.Card {
        id: panel
        width: Math.min(660, sheet.width - Theme.Style.spacing.huge * 2)
        anchors.centerIn: parent
        focus: true
        Keys.onReturnPressed: sheet.begin()
        Keys.onEnterPressed: sheet.begin()
        Keys.onEscapePressed: sheet.cancel()

        // Small windows scroll the form rather than clip it.
        O.ScrollArea {
            Layout.fillWidth: true
            maxHeight: sheet.height - Theme.Style.spacing.huge * 2 - Theme.Style.spacing.panelPadding * 2

            ColumnLayout {
                width: parent.width - Theme.Style.spacing.xxxl
                spacing: Theme.Style.spacing.panelGap

        O.Heading { level: "display"; text: qsTr("New quiz"); Layout.fillWidth: true }

        ColumnLayout {
            spacing: Theme.Style.spacing.md
            Layout.fillWidth: true
            visible: players.list.length > 1 || players.canManage
            O.SectionHeader { text: qsTr("Who is playing") }
            Flow {
                Layout.fillWidth: true
                spacing: Theme.Style.spacing.md
                Repeater {
                    model: players.list
                    delegate: Row {
                        required property var modelData
                        spacing: Theme.Style.spacing.sm
                        PlayerBadge { name: modelData.name; colour: modelData.colour; anchors.verticalCenter: parent.verticalCenter }
                        O.Button {
                            bordered: true
                            selected: modelData.id === players.currentId
                            text: modelData.name
                            onClicked: players.setCurrent(modelData.id)
                        }
                    }
                }
                O.Button {
                    bordered: true
                    text: qsTr("+ New player")
                    onClicked: sheet.addPlayer()
                }
            }
        }

        ColumnLayout {
            spacing: Theme.Style.spacing.md
            Layout.fillWidth: true
            O.SectionHeader { text: qsTr("Where") }
            Flow {
                Layout.fillWidth: true
                spacing: Theme.Style.spacing.md
                Repeater {
                    model: app.namesRevision >= 0 ? app.regions() : []
                    delegate: O.Button {
                        required property var modelData
                        bordered: true
                        text: modelData.name
                        selected: modelData.key === sheet.region
                        onClicked: sheet.region = modelData.key
                    }
                }
            }
        }

        ColumnLayout {
            visible: sheet.region !== "water"
            spacing: Theme.Style.spacing.md
            Layout.fillWidth: true
            O.SectionHeader { text: qsTr("Find by") }
            Flow {
                Layout.fillWidth: true
                spacing: Theme.Style.spacing.md
                Repeater {
                    model: [
                        { key: "country", label: qsTr("Country name") },
                        { key: "capital", label: qsTr("Capital") },
                        { key: "flag", label: qsTr("Flag") },
                        { key: "currency-find", label: qsTr("Currency") }
                    ]
                    delegate: O.Button {
                        required property var modelData
                        bordered: true
                        text: modelData.label
                        selected: modelData.key === sheet.prompt || (modelData.key === "currency-find" && sheet.currency)
                        onClicked: sheet.prompt = modelData.key
                    }
                }
            }
            O.RadioGroup {
                visible: sheet.currency
                Layout.fillWidth: true
                options: [
                    { value: "currency-find", label: qsTr("Find the country"), description: qsTr("Given a currency, click a country that uses it.") },
                    { value: "currency-pick", label: qsTr("Name the currency"), description: qsTr("Given a country, pick its currency from four.") }
                ]
                value: sheet.prompt
                onChanged: value => sheet.prompt = value
            }
        }

        O.RadioGroup {
            Layout.fillWidth: true
            options: [
                { value: "soft", label: qsTr("Soft"), description: qsTr("Hints when you ask. The answer lights up after two misses.") },
                { value: "hard", label: qsTr("Hard"), description: qsTr("No hints, no reveal. Counts towards mastery.") }
            ]
            value: sheet.hard ? "hard" : "soft"
            onChanged: value => sheet.hard = value === "hard"
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.Style.spacing.xxxl
            O.Checkbox {
                Layout.fillWidth: true
                visible: sheet.prompt !== "currency-pick" || sheet.region === "water"
                label: qsTr("Keep found places marked")
                checked: sheet.sticky
                onToggled: sheet.sticky = !sheet.sticky
            }
            Item { Layout.fillWidth: true; visible: sheet.prompt === "currency-pick" && sheet.region !== "water" }
            AppText { text: qsTr("Play on"); color: Theme.Color.textDim }
            O.ButtonGroup {
                focusable: false
                options: [{ value: "map", label: qsTr("Map") }, { value: "globe", label: qsTr("Globe") }]
                value: sheet.view
                onChanged: value => sheet.view = value
            }
        }

        O.Separator { Layout.fillWidth: true }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.Style.spacing.lg
            AppText {
                Layout.fillWidth: true
                text: sheet.region === "water" ? qsTr("%n oceans and seas", "", sheet.count)
                    : sheet.prompt === "currency-find" ? qsTr("%n currencies", "", sheet.count)
                    : qsTr("%n countries", "", sheet.count)
                color: Theme.Color.textDim
            }
            O.Button { bordered: true; text: qsTr("Cancel"); tooltipText: qsTr("Cancel (Esc)"); onClicked: sheet.cancel() }
            O.Button {
                bordered: true
                selected: true
                text: qsTr("Start")
                tooltipText: qsTr("Start (Enter)")
                enabled: sheet.count > 0 && players.list.length > 0
                onClicked: sheet.begin()
            }
        }
            }
        }
    }
}
