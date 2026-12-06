import QtQuick
import QtQuick.Layouts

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
        color: Qt.alpha(theme.background, 0.72)
        MouseArea { anchors.fill: parent; onClicked: sheet.cancel() }
    }

    SurfacePanel {
        id: panel
        width: Math.min(660, sheet.width - theme.space * 8)
        height: Math.min(form.implicitHeight + theme.space * 14, sheet.height - theme.space * 8)
        anchors.centerIn: parent
        focus: true
        Keys.onReturnPressed: sheet.begin()
        Keys.onEnterPressed: sheet.begin()
        Keys.onEscapePressed: sheet.cancel()
        MouseArea { anchors.fill: parent }

        Flickable {
            anchors.fill: parent
            anchors.margins: theme.space * 7
            contentHeight: form.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            ColumnLayout {
                id: form
                width: parent.width
                spacing: theme.space * 5.5

                AppText {
                    text: qsTr("New quiz")
                    font.pixelSize: theme.fontDisplay
                    font.weight: Font.Bold
                }

                ColumnLayout {
                    spacing: theme.space * 2
                    Layout.fillWidth: true
                    visible: players.list.length > 1 || players.canManage
                    SectionLabel { text: qsTr("Who is playing") }
                    Flow {
                        Layout.fillWidth: true
                        spacing: theme.space * 2
                        Repeater {
                            model: players.list
                            delegate: ActionButton {
                                required property var modelData
                                active: modelData.id === players.currentId
                                text: modelData.name
                                textColor: "transparent"
                                implicitWidth: who.implicitWidth + theme.space * 5
                                onClicked: players.setCurrent(modelData.id)
                                Row {
                                    id: who
                                    anchors.centerIn: parent
                                    spacing: theme.space * 2
                                    PlayerBadge { name: modelData.name; colour: modelData.colour; anchors.verticalCenter: parent.verticalCenter }
                                    AppText {
                                        text: modelData.name
                                        font.weight: modelData.id === players.currentId ? Font.DemiBold : Font.Normal
                                        anchors.verticalCenter: parent.verticalCenter
                                    }
                                }
                            }
                        }
                        ActionButton {
                            variant: "ghost"
                            text: qsTr("+ New player")
                            textColor: theme.muted
                            border.width: 1
                            border.color: theme.divider
                            onClicked: sheet.addPlayer()
                        }
                    }
                }

                ColumnLayout {
                    spacing: theme.space * 2
                    Layout.fillWidth: true
                    SectionLabel { text: qsTr("Where") }
                    GridLayout {
                        Layout.fillWidth: true
                        columns: sheet.width < 640 ? 2 : 4
                        columnSpacing: theme.space * 2
                        rowSpacing: theme.space * 2
                        Repeater {
                            model: app.namesRevision >= 0 ? app.regions() : []
                            delegate: ActionButton {
                                required property var modelData
                                Layout.fillWidth: true
                                text: modelData.name
                                active: modelData.key === sheet.region
                                onClicked: sheet.region = modelData.key
                            }
                        }
                    }
                }

                ColumnLayout {
                    visible: sheet.region !== "water"
                    spacing: theme.space * 2
                    Layout.fillWidth: true
                    SectionLabel { text: qsTr("Find by") }
                    GridLayout {
                        Layout.fillWidth: true
                        columns: sheet.width < 640 ? 2 : 4
                        columnSpacing: theme.space * 2
                        rowSpacing: theme.space * 2
                        Repeater {
                            model: [
                                { key: "country", label: qsTr("Country name") },
                                { key: "capital", label: qsTr("Capital") },
                                { key: "flag", label: qsTr("Flag") },
                                { key: "currency-find", label: qsTr("Currency") }
                            ]
                            delegate: ActionButton {
                                required property var modelData
                                Layout.fillWidth: true
                                text: modelData.label
                                active: modelData.key === sheet.prompt || (modelData.key === "currency-find" && sheet.currency)
                                onClicked: sheet.prompt = modelData.key
                            }
                        }
                    }
                    GridLayout {
                        visible: sheet.currency
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: theme.space * 2
                        ActionButton {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            alignLeft: true
                            text: qsTr("Find the country")
                            detail: qsTr("Given a currency, click a country that uses it.")
                            active: sheet.prompt === "currency-find"
                            onClicked: sheet.prompt = "currency-find"
                        }
                        ActionButton {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            alignLeft: true
                            text: qsTr("Name the currency")
                            detail: qsTr("Given a country, pick its currency from four.")
                            active: sheet.prompt === "currency-pick"
                            onClicked: sheet.prompt = "currency-pick"
                        }
                    }
                }

                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: theme.space * 2
                    ActionButton {
                        id: soft
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        Layout.preferredHeight: Math.max(soft.implicitHeight, hardButton.implicitHeight)
                        alignLeft: true
                        text: qsTr("Soft")
                        detail: qsTr("Hints when you ask. The answer lights up after two misses.")
                        active: !sheet.hard
                        onClicked: sheet.hard = false
                    }
                    ActionButton {
                        id: hardButton
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        Layout.preferredHeight: Math.max(soft.implicitHeight, hardButton.implicitHeight)
                        alignLeft: true
                        text: qsTr("Hard")
                        detail: qsTr("No hints, no reveal. Counts towards mastery.")
                        active: sheet.hard
                        onClicked: sheet.hard = true
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: theme.space * 4
                    CheckRow {
                        Layout.fillWidth: true
                        visible: sheet.prompt !== "currency-pick" || sheet.region === "water"
                        text: qsTr("Keep found places marked")
                        checked: sheet.sticky
                        onToggled: checked => sheet.sticky = checked
                    }
                    Item { Layout.fillWidth: true; visible: sheet.prompt === "currency-pick" && sheet.region !== "water" }
                    AppText { text: qsTr("Play on"); color: theme.muted }
                    SegmentSwitch {
                        options: [{ key: "map", label: qsTr("Map") }, { key: "globe", label: qsTr("Globe") }]
                        value: sheet.view
                        onPicked: key => sheet.view = key
                    }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: theme.divider }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: theme.space * 2.5
                    AppText {
                        Layout.fillWidth: true
                        text: sheet.region === "water" ? qsTr("%n oceans and seas", "", sheet.count)
                            : sheet.prompt === "currency-find" ? qsTr("%n currencies", "", sheet.count)
                            : qsTr("%n countries", "", sheet.count)
                        color: theme.muted
                    }
                    ActionButton { text: qsTr("Cancel"); key: "Esc"; onClicked: sheet.cancel() }
                    ActionButton {
                        variant: "primary"
                        text: qsTr("Start")
                        key: "Enter"
                        enabled: sheet.count > 0 && players.list.length > 0
                        onClicked: sheet.begin()
                    }
                }
            }
        }
    }
}
