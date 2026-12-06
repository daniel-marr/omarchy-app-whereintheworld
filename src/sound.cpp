#include "sound.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>

#include "settings.h"

Sound::Sound(Settings *settings, QObject *parent, const QString &player, const QString &cacheDir)
    : QObject(parent), m_settings(settings) {
    m_player = !player.isEmpty() ? player : QStandardPaths::findExecutable("pw-play");
    if (m_player.isEmpty())
        m_player = QStandardPaths::findExecutable("paplay");
    if (m_player.isEmpty()) {
        m_problem = tr("Sounds need pw-play or paplay, and neither is installed.");
        return;
    }
    m_dir = !cacheDir.isEmpty() ? cacheDir : QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + "/sounds";
    if (!QDir().mkpath(m_dir)) {
        m_problem = tr("Can't write sounds to %1.").arg(m_dir);
        return;
    }
    for (const char *name : {"right", "wrong", "finished", "best"}) {
        const QString source = QStringLiteral(":/sounds/%1.wav").arg(QLatin1String(name));
        const QString target = QStringLiteral("%1/%2.wav").arg(m_dir, QLatin1String(name));
        if (QFileInfo(target).size() == QFileInfo(source).size())
            continue;
        QFile::remove(target);
        if (!QFile::copy(source, target)) {
            m_problem = tr("Can't write sounds to %1.").arg(m_dir);
            return;
        }
    }
}

void Sound::play(const QString &name) {
    if (!available() || !m_settings->sound())
        return;
    const QString file = QStringLiteral("%1/%2.wav").arg(m_dir, name);
    if (QFileInfo::exists(file))
        QProcess::startDetached(m_player, {file});
}
