import QtQuick
import Omarchy.Theme as Theme

// Body text in the Omarchy font at the kit's body size. The kit has no plain
// text type (Heading, KeyValue and the rest draw their own), so this is the
// one text primitive the app adds: tokens only, and elided by default.
Text {
    color: Theme.Color.foreground
    font.family: Theme.Style.font.family
    font.pixelSize: Theme.Style.font.body
    elide: Text.ElideRight
    textFormat: Text.PlainText
}
