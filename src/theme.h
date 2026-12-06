#pragma once

#include <QColor>
#include <QFileSystemWatcher>
#include <QHash>
#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QVariantList>

// Everything visual that Omarchy decides: the palette from colors.toml, the
// type scale and control tokens from shell.toml, the font from fontconfig,
// and corner rounding from Hyprland. All of it follows live. QML never
// hard-codes a colour, size or radius; it reads them here.
class Theme : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool dark READ dark NOTIFY changed)
    Q_PROPERTY(QColor background READ background NOTIFY changed)
    Q_PROPERTY(QColor panel READ panel NOTIFY changed)
    Q_PROPERTY(QColor ocean READ ocean NOTIFY changed)
    Q_PROPERTY(QColor foreground READ foreground NOTIFY changed)
    Q_PROPERTY(QColor muted READ muted NOTIFY changed)
    Q_PROPERTY(QColor divider READ divider NOTIFY changed)
    Q_PROPERTY(QColor accent READ accent NOTIFY changed)
    Q_PROPERTY(QColor accentForeground READ accentForeground NOTIFY changed)
    Q_PROPERTY(QColor right READ right NOTIFY changed)
    Q_PROPERTY(QColor wrong READ wrong NOTIFY changed)
    Q_PROPERTY(QColor dimLand READ dimLand NOTIFY changed)
    Q_PROPERTY(QColor graticule READ graticule NOTIFY changed)
    Q_PROPERTY(QVariantList mapPalette READ mapPalette NOTIFY changed)
    Q_PROPERTY(QVariantList playerPalette READ playerPalette NOTIFY changed)
    Q_PROPERTY(bool monochrome READ monochrome NOTIFY changed)

    Q_PROPERTY(QColor controlBorder READ controlBorder NOTIFY changed)
    Q_PROPERTY(QColor controlFill READ controlFill NOTIFY changed)
    Q_PROPERTY(QColor hoverFill READ hoverFill NOTIFY changed)
    Q_PROPERTY(QColor selectedFill READ selectedFill NOTIFY changed)
    Q_PROPERTY(QColor pressedFill READ pressedFill NOTIFY changed)
    Q_PROPERTY(int controlBorderWidth READ controlBorderWidth NOTIFY changed)

    Q_PROPERTY(QString fontFamily READ fontFamily NOTIFY changed)
    Q_PROPERTY(int fontCaption READ fontCaption NOTIFY changed)
    Q_PROPERTY(int fontSmall READ fontSmall NOTIFY changed)
    Q_PROPERTY(int fontBody READ fontBody NOTIFY changed)
    Q_PROPERTY(int fontSubtitle READ fontSubtitle NOTIFY changed)
    Q_PROPERTY(int fontTitle READ fontTitle NOTIFY changed)
    Q_PROPERTY(int fontHeading READ fontHeading NOTIFY changed)
    Q_PROPERTY(int fontDisplay READ fontDisplay NOTIFY changed)
    Q_PROPERTY(int fontDisplayLarge READ fontDisplayLarge NOTIFY changed)
    Q_PROPERTY(qreal space READ space NOTIFY changed)

    Q_PROPERTY(int radius READ radius NOTIFY changed)
    Q_PROPERTY(int radiusSmall READ radiusSmall NOTIFY changed)

public:
    // Tests pass a directory standing in for ~/.local/state/omarchy/current
    // and fake hyprctl and fc-match commands; an empty string disables one.
    explicit Theme(const QString &currentDirectory = {}, QObject *parent = nullptr,
                   const QString &hyprctl = {}, const QString &fcMatch = {});
    ~Theme() override;

    bool dark() const { return m_dark; }
    QColor background() const { return m_background; }
    QColor panel() const { return m_panel; }
    QColor ocean() const { return m_ocean; }
    QColor foreground() const { return m_foreground; }
    QColor muted() const { return m_muted; }
    QColor divider() const { return m_divider; }
    QColor accent() const { return m_accent; }
    QColor accentForeground() const;
    QColor right() const { return m_right; }
    QColor wrong() const { return m_wrong; }
    QColor dimLand() const { return m_dimLand; }
    QColor graticule() const { return m_graticule; }
    QVariantList mapPalette() const;
    QVariantList playerPalette() const;
    QList<QColor> mapColors() const { return m_mapColors; }
    bool monochrome() const { return m_monochrome; }

    QColor controlBorder() const { return m_controlBorder; }
    QColor controlFill() const { return m_controlFill; }
    QColor hoverFill() const { return m_hoverFill; }
    QColor selectedFill() const { return m_selectedFill; }
    QColor pressedFill() const { return m_pressedFill; }
    int controlBorderWidth() const { return m_controlBorderWidth; }

    QString fontFamily() const { return m_fontFamily; }
    int fontCaption() const { return size("caption"); }
    int fontSmall() const { return size("body-small"); }
    int fontBody() const { return size("body"); }
    int fontSubtitle() const { return size("subtitle"); }
    int fontTitle() const { return size("title"); }
    int fontHeading() const { return size("heading"); }
    int fontDisplay() const { return size("display"); }
    int fontDisplayLarge() const { return size("display-large"); }
    qreal space() const { return m_space; }

    int radius() const { return m_radius; }
    int radiusSmall() const { return qMin(4, m_radius); }

    // One level of TOML: "[section]" headers and key = value lines. Keys
    // outside any section use the empty section name. Enough for Omarchy's
    // colors.toml and shell.toml, which is all this reads.
    static QHash<QString, QHash<QString, QString>> readToml(const QString &path);
    static double contrast(const QColor &a, const QColor &b);
    static QColor mix(const QColor &a, const QColor &b, double t);

signals:
    void changed();

private:
    void reload();
    void refreshRounding();
    void refreshFont();
    void derive(const QHash<QString, QString> &colors, const QHash<QString, QHash<QString, QString>> &shell);
    int size(const char *token) const;

    QString m_directory;
    QFileSystemWatcher m_watcher;
    QTimer m_debounce;

    bool m_dark = true;
    QColor m_background, m_panel, m_ocean, m_foreground, m_muted, m_divider, m_accent;
    QColor m_right, m_wrong, m_dimLand, m_graticule;
    QList<QColor> m_mapColors, m_playerColors;
    bool m_monochrome = false;
    QColor m_controlBorder, m_controlFill, m_hoverFill, m_selectedFill, m_pressedFill;
    int m_controlBorderWidth = 1;
    QHash<QString, int> m_sizes;
    qreal m_space = 4;
    QString m_signature;

    QString m_hyprctl;
    int m_radius = 0;
    QProcess m_roundingProcess;
    QTimer m_roundingPoll, m_roundingTimeout;

    QString m_fcMatch;
    QString m_fontFamily;
    QProcess m_fontProcess;
    QTimer m_fontPoll;
};
