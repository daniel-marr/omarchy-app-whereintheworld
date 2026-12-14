import QtQuick
import Omarchy.Theme as Theme
import Omarchy.Ui as O

// The regions as the kit's ButtonGroup over the map, 1 to 8 on the keyboard.
// Scrolls sideways when the window is too narrow for all of them. The group is
// used as it comes; the only addition is a plain window-coloured backing so
// the map never shows through the chips' labels.
Flickable {
    id: root
    property string region
    signal picked(string key)

    height: group.height + Theme.Style.spacing.sm * 2
    contentWidth: group.width + Theme.Style.spacing.sm * 2
    contentHeight: height
    flickableDirection: Flickable.HorizontalFlick
    boundsBehavior: Flickable.StopAtBounds
    clip: true

    Rectangle {
        width: group.width + Theme.Style.spacing.sm * 2
        height: group.height + Theme.Style.spacing.sm * 2
        radius: Theme.Style.cornerRadius
        color: Theme.Color.background
    }

    O.ButtonGroup {
        id: group
        x: Theme.Style.spacing.sm
        y: Theme.Style.spacing.sm
        focusable: false
        options: app.namesRevision >= 0 ? app.regions().map(r => ({ value: r.key, label: r.name })) : []
        value: root.region
        onChanged: value => root.picked(value)
    }
}
