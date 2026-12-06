import QtQuick

// A player's initial on their colour. A true circle, so it keeps its shape
// whatever the theme's rounding.
Rectangle {
    property string name
    property int colour: 0
    property real size: Math.round(theme.fontBody * 1.75)

    width: size
    height: size
    radius: size / 2
    color: theme.playerPalette.length ? theme.playerPalette[colour % theme.playerPalette.length] : theme.accent

    AppText {
        anchors.centerIn: parent
        text: parent.name.length ? parent.name.charAt(0).toUpperCase() : "?"
        font.pixelSize: Math.round(parent.size * 0.48)
        font.weight: Font.Bold
        color: theme.dark ? theme.background : "white"
    }
}
