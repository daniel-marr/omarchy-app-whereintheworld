import QtQuick
import "icons.js" as Icons

// Sound on or off in one click, or M from anywhere. If the system can't
// play sound the button says why instead of quietly doing nothing.
IconButton {
    enabled: sound.available
    icon: settings.sound && sound.available ? Icons.speaker : Icons.speakerOff
    iconColor: settings.sound && sound.available ? theme.foreground : theme.muted
    tip: !sound.available ? sound.problem : settings.sound ? qsTr("Sound on (M)") : qsTr("Sound off (M)")
    onClicked: settings.toggleSound()
}
