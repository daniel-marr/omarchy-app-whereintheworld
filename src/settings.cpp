#include "settings.h"

#include <QStandardPaths>

Settings::Settings(const QString &path, QObject *parent)
    : QObject(parent),
      m_settings(path.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation) + "/config.ini" : path,
                 QSettings::IniFormat) {}

void Settings::set(const char *key, const QVariant &v) {
    if (m_settings.value(QLatin1String(key)) == v)
        return;
    m_settings.setValue(QLatin1String(key), v);
    m_settings.sync();
    emit changed();
}
