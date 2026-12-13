import QtQuick
import QtQuick.Layouts
import Omarchy.Theme as Theme
import Omarchy.Ui as O

// Facts about the place picked on the map or in search.
O.Card {
    id: card
    property string placeId
    property string view
    readonly property var info: placeId !== "" && app.namesRevision >= 0 ? app.place(placeId) : ({})
    signal closed()
    signal quizRegion(string region)
    signal toggleView()

    RowLayout {
        spacing: Theme.Style.spacing.xxxl
        Layout.fillWidth: true

        FlagImage {
            visible: !!card.info.flag
            source: card.info.flag || ""
            flagWidth: Theme.Style.font.body * 4.6
        }
        ColumnLayout {
            spacing: Theme.Style.spacing.xxs
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.minimumWidth: 0
            FittedTitle {
                text: card.info.name || ""
            }
            AppText {
                Layout.fillWidth: true
                text: card.info.water ? card.info.kindName : (card.info.subregion || "")
                color: Theme.Color.textDim
                wrapMode: Text.WordWrap
                elide: Text.ElideNone
            }
        }
        O.IconButton {
            Layout.alignment: Qt.AlignTop
            iconText: "\u{F0156}"
            tooltipText: qsTr("Close (Esc)")
            onClicked: card.closed()
        }
    }

    AppText {
        visible: !!card.info.status
        text: card.info.status || ""
        font.pixelSize: Theme.Style.font.bodySmall
        color: Theme.Color.textDim
        Layout.fillWidth: true
    }

    AppText {
        visible: !!card.info.water
        text: card.info.fact || ""
        wrapMode: Text.WordWrap
        elide: Text.ElideNone
        Layout.fillWidth: true
    }

    // The kit's KeyValue doesn't wrap, and a country's neighbours run long.
    GridLayout {
        visible: !card.info.water
        columns: 2
        columnSpacing: Theme.Style.spacing.xxxl
        rowSpacing: Theme.Style.spacing.md
        Layout.fillWidth: true

        component Fact: AppText {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            elide: Text.ElideNone
        }
        component Key: AppText {
            color: Theme.Color.textDim
            Layout.alignment: Qt.AlignTop
        }

        Key { text: qsTr("Capital"); visible: !!card.info.capital }
        Fact { text: card.info.capital || ""; visible: !!card.info.capital }
        Key { text: qsTr("Population"); visible: !!card.info.population }
        Fact { text: card.info.population || ""; visible: !!card.info.population }
        Key { text: qsTr("Area"); visible: !!card.info.area }
        Fact { text: card.info.area || ""; visible: !!card.info.area }
        Key { text: qsTr("Currency"); visible: !!card.info.currency }
        Fact { text: card.info.currency || ""; visible: !!card.info.currency }
        Key { text: qsTr("Borders"); visible: !!card.info.borders }
        Fact { text: card.info.borders || ""; visible: !!card.info.borders }
    }

    ColumnLayout {
        spacing: Theme.Style.spacing.md
        Layout.fillWidth: true

        O.Button {
            Layout.fillWidth: true
            bordered: true
            selected: true
            visible: !!card.info.regionKey || !!card.info.water
            text: card.info.water ? qsTr("Quiz oceans and seas") : qsTr("Quiz %1").arg(card.info.region || "")
            onClicked: card.quizRegion(card.info.water ? "water" : card.info.regionKey)
        }
        O.Button {
            Layout.fillWidth: true
            bordered: true
            text: card.view === "globe" ? qsTr("Show on the map") : qsTr("Show on the globe")
            onClicked: card.toggleView()
        }
    }
}
