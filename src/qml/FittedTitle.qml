import QtQuick
import QtQuick.Layouts
import Omarchy.Theme as Theme

// A big title that wraps between words and, when one word is too wide for
// the space it has (Turkmenistan on a narrow card), shrinks just enough for
// that word to fit instead of running past the edge.
AppText {
    id: title
    property int fullSize: Theme.Style.font.display
    property int smallestSize: Theme.Style.font.title
    readonly property string longestWord: text.split(/[\s‐-]+/).reduce((a, b) => b.length > a.length ? b : a, "")

    TextMetrics {
        id: wordMetrics
        font.family: title.font.family
        font.weight: title.font.weight
        font.pixelSize: title.fullSize
        text: title.longestWord
    }

    // Take the width the layout offers rather than asking for the whole
    // unwrapped name, so neighbours such as a close button keep their room.
    Layout.fillWidth: true
    Layout.preferredWidth: 1
    Layout.minimumWidth: 0
    font.weight: Font.Bold
    font.pixelSize: width > 0 && wordMetrics.advanceWidth > width
        ? Math.max(smallestSize, Math.floor(fullSize * width / wordMetrics.advanceWidth * 0.98))
        : fullSize
    wrapMode: Text.Wrap
    elide: Text.ElideNone
}
