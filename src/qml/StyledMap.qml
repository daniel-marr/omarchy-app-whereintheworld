import QtQuick
import Omarchy.Theme as Theme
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
    fillPalette: atlas ? ["#f6df7c", "#f3b26c", "#c9b5e4", "#efb0cf", "#dcc89c", "#b6c6ec"] : MapPalette.fills
    oceanColor: atlas ? "#8fcbe8" : MapPalette.ocean
    dimColor: atlas ? "#e4dfd1" : MapPalette.dimLand
    borderColor: atlas ? "#707070" : satellite ? Qt.rgba(1, 1, 1, 0.4) : MapPalette.ocean
    graticuleColor: atlas ? "#80c0dd" : satellite ? Qt.rgba(1, 1, 1, 0.07) : MapPalette.graticule
    rimColor: atlas ? "#5d8fa8" : satellite ? Qt.rgba(1, 1, 1, 0.35) : Theme.Color.track
    labelColor: atlas ? "#1f2328" : satellite ? "#ffffff" : Theme.Color.foreground
    labelOutlineColor: satellite ? Qt.rgba(0, 0, 0, 0.85) : "transparent"
    accentColor: atlas ? "#1f5fd6" : satellite ? "#ffd60a" : Theme.Color.accent
    rightColor: atlas ? "#2e9e3e" : satellite ? "#3ddc5a" : MapPalette.right
    wrongColor: atlas ? "#d93025" : satellite ? "#ff4d4d" : MapPalette.wrong
    labelFont: Qt.font({ family: Theme.Style.font.family, pixelSize: Theme.Style.font.caption, weight: Font.Medium })
}
