import QtQuick
import QtQuick.Layouts
import "icons.js" as Icons

// Facts about the place picked on the map or in search.
SurfacePanel {
    id: card
    property string placeId
    property string view
    readonly property var info: placeId !== "" && app.namesRevision >= 0 ? app.place(placeId) : ({})
    signal closed()
    signal quizRegion(string region)
    signal toggleView()

    implicitHeight: body.implicitHeight + theme.space * 10

    ColumnLayout {
        id: body
        anchors.fill: parent
        anchors.margins: theme.space * 5
        spacing: theme.space * 4

        RowLayout {
            spacing: theme.space * 3.5
            Layout.fillWidth: true

            FlagImage {
                visible: !!card.info.flag
                source: card.info.flag || ""
                flagWidth: theme.fontBody * 4.6
            }
            ColumnLayout {
                spacing: 2
                Layout.fillWidth: true
                AppText {
                    Layout.fillWidth: true
                    text: card.info.name || ""
                    font.pixelSize: theme.fontDisplay
                    font.weight: Font.Bold
                    wrapMode: Text.WordWrap
                    elide: Text.ElideNone
                }
                AppText {
                    Layout.fillWidth: true
                    text: card.info.water ? card.info.kindName : (card.info.subregion || "")
                    color: theme.muted
                    wrapMode: Text.WordWrap
                    elide: Text.ElideNone
                }
            }
            IconButton {
                Layout.alignment: Qt.AlignTop
                icon: Icons.close
                tip: qsTr("Close (Esc)")
                onClicked: card.closed()
            }
        }

        AppText {
            visible: !!card.info.status
            text: card.info.status || ""
            font.pixelSize: theme.fontSmall
            color: theme.muted
            Layout.fillWidth: true
        }

        AppText {
            visible: !!card.info.water
            text: card.info.fact || ""
            wrapMode: Text.WordWrap
            elide: Text.ElideNone
            Layout.fillWidth: true
            lineHeight: 1.3
        }

        GridLayout {
            visible: !card.info.water
            columns: 2
            columnSpacing: theme.space * 4
            rowSpacing: theme.space * 2.5
            Layout.fillWidth: true

            component Fact: AppText {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                elide: Text.ElideNone
            }
            component Key: AppText {
                color: theme.muted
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
            spacing: theme.space * 2
            Layout.fillWidth: true

            ActionButton {
                Layout.fillWidth: true
                variant: "primary"
                visible: !!card.info.regionKey || !!card.info.water
                text: card.info.water ? qsTr("Quiz oceans and seas") : qsTr("Quiz %1").arg(card.info.region || "")
                onClicked: card.quizRegion(card.info.water ? "water" : card.info.regionKey)
            }
            ActionButton {
                Layout.fillWidth: true
                text: card.view === "globe" ? qsTr("Show on the map") : qsTr("Show on the globe")
                onClicked: card.toggleView()
            }
        }
    }
}
