// Theme watching and Hyprland rounding follow Omacut (MIT, David Heinemeier
// Hansson); the palette, type scale and font handling are this app's.
#include "theme.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <cmath>

namespace {

// The shell's type scale at its default base size of 12, in px. The app reads
// a little larger than a status bar, so every token is scaled by 7/6: body
// text is 14 px at Omarchy's default and grows with the user's base-size.
const QList<QPair<const char *, double>> kTokens = {
    {"caption", 10}, {"body-small", 11}, {"body", 12}, {"subtitle", 13},
    {"title", 14}, {"heading", 16}, {"display", 24}, {"display-large", 28},
};
constexpr double kAppScale = 7.0 / 6.0;

double luminance(const QColor &c) {
    auto linear = [](double v) { return v <= .04045 ? v / 12.92 : std::pow((v + .055) / 1.055, 2.4); };
    return .2126 * linear(c.redF()) + .7152 * linear(c.greenF()) + .0722 * linear(c.blueF());
}

QColor parseColor(const QString &value) {
    QColor c(value);
    return c.isValid() ? c : QColor();
}

// Whether a theme colour is really the hue its name promises. Some themes
// (Solitude) are monochrome and define "green" and "red" as greys.
bool looksLike(const QColor &c, int hueFrom, int hueTo, double minSaturation) {
    if (!c.isValid())
        return false;
    const int h = c.hslHue();
    const bool inRange = hueFrom <= hueTo ? (h >= hueFrom && h <= hueTo) : (h >= hueFrom || h <= hueTo);
    return h >= 0 && inRange && c.hslSaturationF() >= minSaturation && c.lightnessF() > .2 && c.lightnessF() < .85;
}

} // namespace

Theme::Theme(const QString &directory, QObject *parent, const QString &hyprctl, const QString &fcMatch)
    : QObject(parent),
      m_directory(directory.isEmpty() ? QDir::homePath() + "/.local/state/omarchy/current" : directory) {
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(80);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] { m_debounce.start(); });
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this] { m_debounce.start(); });
    connect(&m_debounce, &QTimer::timeout, this, &Theme::reload);

    // Corners follow Hyprland's effective rounding, which themes and personal
    // overrides can both set, so ask hyprctl rather than reading its config.
    // Without Hyprland the corners stay sharp, like Omarchy's default.
    m_hyprctl = !hyprctl.isEmpty() ? hyprctl
              : directory.isEmpty() && !qEnvironmentVariableIsEmpty("HYPRLAND_INSTANCE_SIGNATURE")
                  ? QStandardPaths::findExecutable("hyprctl") : QString();
    m_roundingTimeout.setSingleShot(true);
    m_roundingTimeout.setInterval(500);
    connect(&m_roundingTimeout, &QTimer::timeout, &m_roundingProcess, &QProcess::kill);
    connect(&m_roundingProcess, &QProcess::errorOccurred, this, [this] { m_roundingTimeout.stop(); });
    connect(&m_roundingProcess, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        m_roundingTimeout.stop();
        const auto value = QJsonDocument::fromJson(m_roundingProcess.readAllStandardOutput()).object().value("int");
        if (code != 0 || status != QProcess::NormalExit || !value.isDouble() || value.toInt(-1) < 0)
            return;
        if (value.toInt() != m_radius) {
            m_radius = value.toInt();
            emit changed();
        }
    });
    m_roundingPoll.setInterval(1000);
    connect(&m_roundingPoll, &QTimer::timeout, this, &Theme::refreshRounding);
    if (!m_hyprctl.isEmpty())
        m_roundingPoll.start();

    // Omarchy's font is whatever fontconfig resolves "monospace" to, which is
    // what `omarchy font set` changes. Asking fc-match keeps this in step
    // with omarchy-font-current without depending on its script.
    m_fcMatch = !fcMatch.isEmpty() ? fcMatch : directory.isEmpty() ? QStandardPaths::findExecutable("fc-match") : QString();
    m_fontFamily = QFontDatabase::systemFont(QFontDatabase::FixedFont).family();
    connect(&m_fontProcess, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        const QString family = QString::fromUtf8(m_fontProcess.readAllStandardOutput()).section(',', 0, 0).trimmed();
        if (code != 0 || status != QProcess::NormalExit || family.isEmpty() || family == m_fontFamily)
            return;
        m_fontFamily = family;
        emit changed();
    });
    m_fontPoll.setInterval(10000);
    connect(&m_fontPoll, &QTimer::timeout, this, &Theme::refreshFont);
    if (!m_fcMatch.isEmpty()) {
        m_fontPoll.start();
        refreshFont();
    }

    reload();
}

Theme::~Theme() {
    for (QProcess *p : {&m_roundingProcess, &m_fontProcess}) {
        if (p->state() != QProcess::NotRunning) {
            p->kill();
            p->waitForFinished(1000);
        }
    }
}

void Theme::refreshRounding() {
    if (m_hyprctl.isEmpty() || m_roundingProcess.state() != QProcess::NotRunning)
        return;
    m_roundingProcess.start(m_hyprctl, {"-j", "getoption", "decoration:rounding"});
    m_roundingTimeout.start();
}

void Theme::refreshFont() {
    if (m_fcMatch.isEmpty() || m_fontProcess.state() != QProcess::NotRunning)
        return;
    m_fontProcess.start(m_fcMatch, {"monospace", "-f", "%{family}"});
}

QHash<QString, QHash<QString, QString>> Theme::readToml(const QString &path) {
    QHash<QString, QHash<QString, QString>> out;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return out;
    static const QRegularExpression section(R"(^\s*\[([A-Za-z0-9_.-]+)\]\s*$)");
    static const QRegularExpression pair(R"re(^\s*([A-Za-z0-9_-]+)\s*=\s*(?:"([^"]*)"|'([^']*)'|([^#\s]+)))re");
    QString current;
    const auto lines = QString::fromUtf8(file.readAll()).split('\n');
    for (const QString &line : lines) {
        if (line.trimmed().startsWith('#'))
            continue;
        if (const auto m = section.match(line); m.hasMatch()) {
            current = m.captured(1);
            continue;
        }
        if (const auto m = pair.match(line); m.hasMatch()) {
            const QString value = !m.captured(2).isNull() ? m.captured(2) : !m.captured(3).isNull() ? m.captured(3) : m.captured(4);
            out[current].insert(m.captured(1), value);
        }
    }
    return out;
}

double Theme::contrast(const QColor &a, const QColor &b) {
    const double la = luminance(a) + .05, lb = luminance(b) + .05;
    return la > lb ? la / lb : lb / la;
}

QColor Theme::mix(const QColor &a, const QColor &b, double t) {
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t, a.greenF() + (b.greenF() - a.greenF()) * t,
                            a.blueF() + (b.blueF() - a.blueF()) * t);
}

// Black or white, whichever reads on the accent (WCAG relative luminance).
QColor Theme::accentForeground() const {
    return luminance(m_accent) > .179 ? QColor(Qt::black) : QColor(Qt::white);
}

QVariantList Theme::mapPalette() const {
    QVariantList out;
    for (const auto &c : m_mapColors)
        out << c;
    return out;
}

QVariantList Theme::playerPalette() const {
    QVariantList out;
    for (const auto &c : m_playerColors)
        out << c;
    return out;
}

int Theme::size(const char *token) const {
    return m_sizes.value(QString::fromLatin1(token), 14);
}

void Theme::derive(const QHash<QString, QString> &colors, const QHash<QString, QHash<QString, QString>> &shell) {
    auto color = [&](const char *key, const QColor &fallback) {
        const QColor c = parseColor(colors.value(QString::fromLatin1(key)));
        return c.isValid() ? c : fallback;
    };

    // Omarchy's own defaults (the Solitude-like greys) when a key is missing.
    m_background = color("background", QColor("#101315"));
    m_foreground = color("foreground", QColor("#cacccc"));
    const QString mode = colors.value("mode");
    m_dark = mode.isEmpty() ? luminance(m_background) < luminance(m_foreground) : mode != "light";
    m_accent = color("accent", QColor("#FFD60A"));

    // Panels sit one step off the window. Themes often set lighter_background
    // equal to background, so it is only used when it really differs.
    const QColor lighter = color("lighter_background", QColor());
    m_panel = lighter.isValid() && contrast(lighter, m_background) > 1.04 ? lighter : mix(m_background, m_foreground, .05);
    const QColor darker = color("dark_background", QColor());
    m_ocean = darker.isValid() && contrast(darker, m_background) > 1.04
                  ? darker : mix(m_background, m_dark ? QColor(Qt::black) : m_foreground, m_dark ? .3 : .07);

    m_divider = mix(m_panel, m_foreground, .14);
    // Secondary text is pulled toward the foreground until it reads on panels.
    m_muted = mix(m_foreground, m_panel, .3);
    for (double t = .3; t > 0 && contrast(m_muted, m_panel) < 4.5; t -= .03)
        m_muted = mix(m_foreground, m_panel, t);

    // Map fills: six theme hues pulled most of the way toward the window, so
    // they sit behind text and keep neighbours apart. A monochrome theme gets
    // six lightness steps of its foreground instead.
    // Green and red are kept for right and wrong, so the fills come from the
    // theme's other hues, and any that lean green or red (Gruvbox's "cyan"
    // is green) are pulled toward blue.
    const QColor blue = color("blue", {}), yellow = color("yellow", {}), magenta = color("magenta", {}), cyan = color("cyan", {});
    QList<QColor> hues = {blue, yellow, magenta, cyan,
                          blue.isValid() && magenta.isValid() ? mix(blue, magenta, .5) : QColor(),
                          yellow.isValid() ? mix(yellow, m_foreground, .45) : QColor()};
    for (auto &h : hues) {
        if (!h.isValid() || !blue.isValid())
            continue;
        for (int k = 0; k < 3 && (looksLike(h, 75, 170, .15) || looksLike(h, 340, 20, .15)); ++k)
            h = mix(h, blue, .5);
    }
    int saturated = 0;
    QSet<int> hueBuckets;
    for (const auto &h : hues) {
        if (h.isValid() && h.hslSaturationF() > .22 && h.hslHue() >= 0) {
            ++saturated;
            hueBuckets.insert(h.hslHue() / 30);
        }
    }
    m_monochrome = saturated < 4 || hueBuckets.size() < 3;
    m_mapColors.clear();
    m_playerColors.clear();
    const QList<double> steps = {.20, .30, .40, .25, .35, .45};
    for (int i = 0; i < 6; ++i) {
        if (m_monochrome || !hues[i].isValid())
            m_mapColors << mix(m_ocean, m_foreground, m_dark ? steps[i] : steps[i] * .8);
        else
            m_mapColors << mix(m_background, hues[i], m_dark ? .42 : .36);
        m_playerColors << (m_monochrome || !hues[i].isValid() ? mix(m_background, m_foreground, .55 + i * .07) : hues[i]);
    }
    m_dimLand = mix(m_ocean, m_foreground, m_dark ? .09 : .1);
    m_graticule = mix(m_ocean, m_foreground, .07);

    // Right is green and wrong is red as plain fills, so these must really
    // be green and red. The theme's own are used when they are; otherwise a
    // fixed pair tuned for light or dark.
    const QColor green = color("green", {}), brightGreen = color("bright_green", {});
    const QColor red = color("red", {}), brightRed = color("bright_red", {});
    m_right = looksLike(green, 75, 165, .25) ? green : looksLike(brightGreen, 75, 165, .25) ? brightGreen
            : QColor(m_dark ? "#5bbf6a" : "#2f8f3f");
    m_wrong = looksLike(red, 340, 20, .35) ? red : looksLike(brightRed, 340, 20, .35) ? brightRed
            : QColor(m_dark ? "#e5534b" : "#c62828");

    // Control chrome from shell.toml's [controls], as the Omarchy shell draws it.
    const auto controls = shell.value("controls");
    auto alpha = [&](const char *key, double fallback) {
        bool ok = false;
        const double v = controls.value(QString::fromLatin1(key)).toDouble(&ok);
        return ok ? qBound(0.0, v, 1.0) : fallback;
    };
    auto tinted = [&](double a) { QColor c = m_foreground; c.setAlphaF(a); return c; };
    m_controlBorder = tinted(alpha("normal-border-alpha", .4) * .6);
    m_controlFill = tinted(alpha("normal-fill-alpha", .04));
    m_hoverFill = tinted(alpha("hover-cursor-fill-alpha", .08));
    m_selectedFill = tinted(alpha("selected-fill-alpha", .18));
    m_pressedFill = tinted(alpha("pressed-fill-alpha", .22));
    bool ok = false;
    const int width = controls.value("normal-border-width").toInt(&ok);
    m_controlBorderWidth = ok ? qBound(0, width, 4) : 1;

    // Type scale from [font]: base-size is the root, per-token overrides win.
    const auto font = shell.value("font");
    double base = font.value("base-size").toDouble(&ok);
    if (!ok || base < 1)
        base = 12;
    m_sizes.clear();
    for (const auto &[token, px] : kTokens) {
        double v = font.value(QString::fromLatin1(token)).toDouble(&ok);
        if (!ok || v < 1)
            v = px * base / 12.0;
        m_sizes.insert(QString::fromLatin1(token), qMax(8, int(std::lround(v * kAppScale))));
    }
    const auto spacing = shell.value("spacing");
    double scale = spacing.value("scale").toDouble(&ok);
    if (!ok || scale <= 0)
        scale = 1;
    if (spacing.value("scale-with-font", "true") == "true")
        scale *= base / 12.0;
    m_space = 4 * scale;
}

void Theme::reload() {
    refreshRounding();
    const auto paths = m_watcher.files() + m_watcher.directories();
    if (!paths.isEmpty())
        m_watcher.removePaths(paths);

    // A theme switch replaces symlinks and files, so watch the parents too and
    // re-arm after every change. Watching the nearest existing ancestor means
    // installing Omarchy later works without restarting the app.
    QString ancestor = m_directory;
    while (!QFileInfo::exists(ancestor) && ancestor != "/")
        ancestor = QFileInfo(ancestor).absolutePath();
    QStringList candidates{ancestor, QFileInfo(ancestor).absolutePath(), m_directory, m_directory + "/theme",
                           m_directory + "/theme/colors.toml", m_directory + "/theme/shell.toml"};
    candidates.removeDuplicates();
    for (const auto &path : candidates)
        if (QFileInfo::exists(path))
            m_watcher.addPath(path);

    const auto colors = readToml(m_directory + "/theme/colors.toml").value(QString());
    const auto shell = readToml(m_directory + "/theme/shell.toml");
    derive(colors, shell);

    // Only tell QML when something actually changed, so an unrelated file
    // event does not re-render every binding.
    QStringList parts{m_background.name(), m_foreground.name(), m_accent.name(), m_ocean.name(), m_panel.name(),
                      QString::number(m_space), QString::number(m_dark)};
    for (const auto &c : m_mapColors)
        parts << c.name();
    QStringList sizes;
    for (auto it = m_sizes.cbegin(); it != m_sizes.cend(); ++it)
        sizes << it.key() + QString::number(it.value());
    sizes.sort();
    parts << sizes << m_right.name() << m_wrong.name() << m_controlBorder.name(QColor::HexArgb);
    const QString signature = parts.join(',');
    if (signature != m_signature) {
        m_signature = signature;
        emit changed();
    }
}
