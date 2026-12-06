import QtQuick

// Score over the last runs, oldest on the left. Percent on a fixed 0 to 100
// scale so two players' charts compare at a glance.
Canvas {
    id: chart
    property var values: []

    implicitHeight: theme.fontBody * 10
    onValuesChanged: requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()
    Connections { target: theme; function onChanged() { chart.requestPaint() } }

    Accessible.role: Accessible.Chart
    Accessible.name: values.length > 1 ? qsTr("Scores over the last %n runs, from %1% to %2%", "", values.length)
                                         .arg(values[0]).arg(values[values.length - 1])
                   : values.length ? qsTr("One run, %1%").arg(values[0]) : qsTr("No runs yet")

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        const pad = 8
        const w = width - pad * 2, h = height - pad * 2
        ctx.strokeStyle = theme.divider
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
        ctx.strokeStyle = theme.accent
        ctx.lineWidth = 2.5
        ctx.lineJoin = "round"
        ctx.lineCap = "round"
        ctx.beginPath()
        values.forEach((v, i) => i ? ctx.lineTo(x(i), y(v)) : ctx.moveTo(x(i), y(v)))
        ctx.stroke()
        ctx.fillStyle = theme.accent
        values.forEach((v, i) => {
            ctx.beginPath()
            ctx.arc(x(i), y(v), i === values.length - 1 ? 5 : 3.5, 0, Math.PI * 2)
            ctx.fill()
        })
    }
}
