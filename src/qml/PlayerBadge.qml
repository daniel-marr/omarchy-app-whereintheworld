import QtQuick
import Omarchy.Theme as Theme
import WhereInTheWorld

// A player's initial on their colour. Rounded like every other surface,
// so sharp under rounding 0. The colours are the map palette's hues, which
// the kit's Avatar (foreground glass) has no way to carry.
Rectangle {
    property string name
    property int colour: 0
    property real size: Math.round(Theme.Style.font.body * 1.75)

    width: size
    height: size
    radius: Math.min(size / 2, Theme.Style.cornerRadius)
    color: MapPalette.players[colour % MapPalette.players.length]

    AppText {
        anchors.centerIn: parent
        text: parent.name.length ? parent.name.charAt(0).toUpperCase() : "?"
        font.pixelSize: Math.round(parent.size * 0.48)
        font.weight: Font.Bold
        color: MapPalette.dark ? MapPalette.background : "white"
    }
}
