import QtQuick
import Omarchy.Theme as Theme

// A flag at 4:3, with a hairline so white flags don't vanish on light themes.
Rectangle {
    property string source
    property real flagWidth: 64

    width: flagWidth
    height: Math.round(flagWidth * 3 / 4)
    radius: Math.min(height / 2, Theme.Style.cornerRadius)
    color: "transparent"
    border.width: 1
    border.color: Theme.Color.track
    clip: true

    Image {
        anchors.fill: parent
        anchors.margins: 1
        source: parent.source
        sourceSize.width: Math.round(parent.flagWidth * 2)
        sourceSize.height: Math.round(parent.flagWidth * 1.5)
        fillMode: Image.PreserveAspectCrop
        smooth: true
        asynchronous: true
    }
}
