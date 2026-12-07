import QtQuick
import WhereInTheWorld

// The map in one of its three looks. "theme" takes every colour from the
// Omarchy theme; "map" is a classic atlas, light ocean and soft country
// colours, whatever the theme; "satellite" is NASA's Blue Marble with places
// tinted on top. None of the atlas fills is green or red, so right and wrong
// always stand out.
WorldMap {
    property string look: settings.mapStyle
    readonly property bool atlas: look === "map"
    readonly property bool satellite: look === "satellite"

    mapStyle: look
    fillPalette: atlas ? ["#f6df7c", "#f3b26c", "#c9b5e4", "#efb0cf", "#dcc89c", "#b6c6ec"] : theme.mapPalette
    oceanColor: atlas ? "#8fcbe8" : theme.ocean
    dimColor: atlas ? "#e4dfd1" : theme.dimLand
    borderColor: atlas ? "#707070" : satellite ? Qt.rgba(1, 1, 1, 0.4) : theme.ocean
    graticuleColor: atlas ? "#80c0dd" : satellite ? Qt.rgba(1, 1, 1, 0.07) : theme.graticule
    rimColor: atlas ? "#5d8fa8" : satellite ? Qt.rgba(1, 1, 1, 0.35) : theme.divider
    labelColor: atlas ? "#1f2328" : satellite ? "#ffffff" : theme.foreground
    labelOutlineColor: satellite ? Qt.rgba(0, 0, 0, 0.85) : "transparent"
    accentColor: atlas ? "#1f5fd6" : satellite ? "#ffd60a" : theme.accent
    rightColor: atlas ? "#2e9e3e" : satellite ? "#3ddc5a" : theme.right
    wrongColor: atlas ? "#d93025" : satellite ? "#ff4d4d" : theme.wrong
    labelFont: Qt.font({ family: theme.fontFamily, pixelSize: theme.fontCaption, weight: Font.Medium })
}
