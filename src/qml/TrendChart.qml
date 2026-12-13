import QtQuick
import Omarchy.Theme as Theme

// Score over the last runs, oldest on the left. Percent on a fixed 0 to 100
// scale so two players' charts compare at a glance. Drawn by hand, so it
// repaints from the kit's changed hook rather than from a binding.
Canvas {
    id: chart
    property var values: []

    implicitHeight: Theme.Style.font.body * 10
    onValuesChanged: requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()
    // A theme switch changes the tokens, then fades the colours in: repaint
    // when it starts and when it has settled.
    Connections { target: Theme.Tokens; function onChanged() { chart.requestPaint() } }
    Connections { target: Theme.Color; function onFadingChanged() { chart.requestPaint() } }

    Accessible.role: Accessible.Chart
    Accessible.name: values.length > 1 ? qsTr("Scores over the last %n runs, from %1% to %2%", "", values.length)
                                         .arg(values[0]).arg(values[values.length - 1])
                   : values.length ? qsTr("One run, %1%").arg(values[0]) : qsTr("No runs yet")

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        const pad = 8
        const w = width - pad * 2, h = height - pad * 2
        ctx.strokeStyle = Theme.Color.track
        ctx.lineWidth = 1
        for (const p of [0, 50, 100]) {
            const y = pad + h - h * p / 100
            ctx.beginPath()
            ctx.moveTo(pad, Math.round(y) + 0.5)
            ctx.lineTo(pad + w, Math.round(y) + 0.5)
            ctx.stroke()
        }
        if (!values.length)
            return
        const x = i => values.length === 1 ? pad + w / 2 : pad + w * i / (values.length - 1)
        const y = v => pad + h - h * v / 100
        ctx.strokeStyle = Theme.Color.accent
        ctx.lineWidth = 2.5
        ctx.lineJoin = "round"
        ctx.lineCap = "round"
        ctx.beginPath()
        values.forEach((v, i) => i ? ctx.lineTo(x(i), y(v)) : ctx.moveTo(x(i), y(v)))
        ctx.stroke()
        ctx.fillStyle = Theme.Color.accent
        values.forEach((v, i) => {
            ctx.beginPath()
            ctx.arc(x(i), y(v), i === values.length - 1 ? 5 : 3.5, 0, Math.PI * 2)
            ctx.fill()
        })
    }
}
