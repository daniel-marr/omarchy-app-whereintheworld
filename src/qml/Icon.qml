import QtQuick
import QtQuick.Shapes

// A stroke icon from icons.js, drawn as a shape so it takes the theme's
// colour and stays sharp at any size.
Item {
    id: root
    property string path
    property color color: theme.foreground
    property real size: 18
    property real stroke: 2

    implicitWidth: size
    implicitHeight: size

    Shape {
        width: 24
        height: 24
        anchors.centerIn: parent
        scale: root.size / 24
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: root.color
            strokeWidth: root.stroke
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            PathSvg { path: root.path }
        }
    }
}
