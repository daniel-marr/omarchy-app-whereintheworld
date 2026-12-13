pragma Singleton
import QtQuick
import Omarchy.Theme.Native

// The colours only the map needs, which the Omarchy UI kit has no token for:
// six land fills, the ocean, dimmed land, the graticule, and the green and red
// of right and wrong. Everything else in the window is the kit's.
//
// They are derived from the same colors.toml the kit reads, straight from
// ThemeSource, so a theme switch re-derives them. They read the theme's
// resolved target colours rather than Theme.Color, which fades for 280 ms and
// would rebuild the map's geometry colours on every frame of it.
QtObject {
    id: root

    readonly property var named: parse(ThemeSource.colorsText)

    readonly property color background: pick("background", pick("color0", "#101315"))
    readonly property color foreground: pick("foreground", pick("color7", "#cacccc"))
    readonly property bool dark: named.mode ? named.mode !== "light" : luminance(background) < luminance(foreground)

    readonly property color ocean: {
        const darker = pick("dark_background", "")
        return darker !== "" && contrast(darker, background) > 1.04
            ? darker : mix(background, dark ? "#000000" : foreground, dark ? 0.3 : 0.07)
    }
    readonly property color dimLand: mix(ocean, foreground, dark ? 0.09 : 0.1)
    readonly property color graticule: mix(ocean, foreground, 0.07)

    // Six hues pulled most of the way toward the window so they sit behind
    // text and keep neighbours apart. Green and red are kept for right and
    // wrong, so the fills come from the theme's other hues, and any that lean
    // green or red (Gruvbox's "cyan" is green) are pulled toward blue. A
    // monochrome theme gets six lightness steps of its foreground instead.
    readonly property var hues: {
        const blue = pick("blue", ""), yellow = pick("yellow", ""), magenta = pick("magenta", ""), cyan = pick("cyan", "")
        const list = [blue, yellow, magenta, cyan,
                      blue !== "" && magenta !== "" ? mix(blue, magenta, 0.5) : "",
                      yellow !== "" ? mix(yellow, foreground, 0.45) : ""]
        return list.map(h => {
            if (h === "" || blue === "")
                return h
            for (let k = 0; k < 3 && (looksLike(h, 75, 170, 0.15) || looksLike(h, 340, 20, 0.15)); ++k)
                h = mix(h, blue, 0.5)
            return h
        })
    }
    readonly property bool monochrome: {
        let saturated = 0
        const buckets = {}
        for (const h of hues) {
            if (h === "") continue
            const c = Qt.color(h)
            if (c.hslSaturation > 0.22 && c.hslHue >= 0) {
                ++saturated
                buckets[Math.floor(c.hslHue * 360 / 30)] = true
            }
        }
        return saturated < 4 || Object.keys(buckets).length < 3
    }
    readonly property var fills: {
        const steps = [0.20, 0.30, 0.40, 0.25, 0.35, 0.45]
        return steps.map((s, i) => monochrome || hues[i] === ""
            ? mix(ocean, foreground, dark ? s : s * 0.8)
            : mix(background, hues[i], dark ? 0.42 : 0.36))
    }
    // Player badges: the hues themselves, or greys in a monochrome theme.
    readonly property var players: hues.map((h, i) => monochrome || h === ""
        ? mix(background, foreground, 0.55 + i * 0.07) : Qt.color(h))

    // Right is green and wrong is red as plain fills, so these must really be
    // green and red: the theme's own when they are, otherwise a fixed pair.
    readonly property color right: {
        const g = pick("green", ""), bg = pick("bright_green", "")
        return g !== "" && looksLike(g, 75, 165, 0.25) ? g : bg !== "" && looksLike(bg, 75, 165, 0.25) ? bg
            : dark ? "#5bbf6a" : "#2f8f3f"
    }
    readonly property color wrong: {
        const r = pick("red", ""), br = pick("bright_red", "")
        return r !== "" && looksLike(r, 340, 20, 0.35) ? r : br !== "" && looksLike(br, 340, 20, 0.35) ? br
            : dark ? "#e5534b" : "#c62828"
    }

    function parse(raw) {
        const out = {}
        for (const line of String(raw || "").split("\n")) {
            const mode = line.match(/^\s*mode\s*=\s*["']?([A-Za-z]+)/)
            if (mode) out.mode = mode[1].toLowerCase()
            const m = line.match(/^\s*([A-Za-z0-9_-]+)\s*=\s*["']?(#[0-9A-Fa-f]{6})/)
            if (m) out[m[1]] = m[2]
        }
        return out
    }
    function pick(key, fallback) {
        return named[key] !== undefined ? named[key] : fallback
    }
    function luminance(color) {
        const c = Qt.color(color)
        const lin = v => v <= 0.04045 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4)
        return 0.2126 * lin(c.r) + 0.7152 * lin(c.g) + 0.0722 * lin(c.b)
    }
    function contrast(a, b) {
        const la = luminance(a) + 0.05, lb = luminance(b) + 0.05
        return la > lb ? la / lb : lb / la
    }
    function mix(a, b, t) {
        const x = Qt.color(a), y = Qt.color(b)
        return Qt.rgba(x.r + (y.r - x.r) * t, x.g + (y.g - x.g) * t, x.b + (y.b - x.b) * t, 1)
    }
    // Whether a colour really is the hue its name promises. Some themes
    // (Solitude) are monochrome and define "green" and "red" as greys.
    function looksLike(color, hueFrom, hueTo, minSaturation) {
        const c = Qt.color(color)
        const h = c.hslHue * 360
        const inRange = hueFrom <= hueTo ? (h >= hueFrom && h <= hueTo) : (h >= hueFrom || h <= hueTo)
        return c.hslHue >= 0 && inRange && c.hslSaturation >= minSaturation && c.hslLightness > 0.2 && c.hslLightness < 0.85
    }
}
