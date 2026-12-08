#pragma once

#include <QObject>
#include <QSettings>

// Preferences that belong to this computer, in
// ~/.config/whereintheworld/config.ini.
class Settings : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool sound READ sound WRITE setSound NOTIFY changed)
    Q_PROPERTY(bool hard READ hard WRITE setHard NOTIFY changed)
    Q_PROPERTY(bool sticky READ sticky WRITE setSticky NOTIFY changed)
    Q_PROPERTY(QString view READ view WRITE setView NOTIFY changed)
    Q_PROPERTY(bool labels READ labels WRITE setLabels NOTIFY changed)
    Q_PROPERTY(QString region READ region WRITE setRegion NOTIFY changed)
    Q_PROPERTY(QString prompt READ prompt WRITE setPrompt NOTIFY changed)
    Q_PROPERTY(QString player READ player WRITE setPlayer NOTIFY changed)
    // How the map is drawn: "map" (atlas colours, the default), "satellite"
    // or "theme" (Omarchy's colours). The rest of the window always follows Omarchy.
    Q_PROPERTY(QString mapStyle READ mapStyle WRITE setMapStyle NOTIFY changed)

public:
    explicit Settings(const QString &path = {}, QObject *parent = nullptr);

    bool sound() const { return value("sound", true).toBool(); }
    bool hard() const { return value("hard", false).toBool(); }
    bool sticky() const { return value("sticky", true).toBool(); }
    QString view() const { return value("view", "map").toString(); }
    bool labels() const { return value("labels", true).toBool(); }
    QString region() const { return value("region", "world").toString(); }
    QString prompt() const { return value("prompt", "country").toString(); }
    QString player() const { return value("player", QString()).toString(); }
    QString mapStyle() const {
        const QString s = value("mapStyle", "map").toString();
        return s == "theme" || s == "satellite" ? s : QStringLiteral("map");
    }

    void setSound(bool v) { set("sound", v); }
    void setHard(bool v) { set("hard", v); }
    void setSticky(bool v) { set("sticky", v); }
    void setView(const QString &v) { set("view", v); }
    void setLabels(bool v) { set("labels", v); }
    void setRegion(const QString &v) { set("region", v); }
    void setPrompt(const QString &v) { set("prompt", v); }
    void setPlayer(const QString &v) { set("player", v); }
    void setMapStyle(const QString &v) { set("mapStyle", v); }

    Q_INVOKABLE void toggleSound() { setSound(!sound()); }

signals:
    void changed();

private:
    QVariant value(const char *key, const QVariant &fallback) const { return m_settings.value(QLatin1String(key), fallback); }
    void set(const char *key, const QVariant &v);

    QSettings m_settings;
};
