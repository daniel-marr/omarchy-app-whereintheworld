import QtQuick

// Text in the Omarchy font and the theme's foreground. Every label in the
// app is one of these, so a font or theme switch reaches all of them.
Text {
    color: theme.foreground
    font.family: theme.fontFamily
    font.pixelSize: theme.fontBody
    elide: Text.ElideRight
    textFormat: Text.PlainText
}
