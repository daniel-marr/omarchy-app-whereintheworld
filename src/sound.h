#pragma once

#include <QObject>
#include <QString>

class Settings;

// Four short effects (right, wrong, finished, best), played through
// PipeWire's pw-play or PulseAudio's paplay. The WAVs ship inside the
// binary and are written to the cache once, since the players need a file.
class Sound : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool available READ available CONSTANT)
    Q_PROPERTY(QString problem READ problem CONSTANT)

public:
    explicit Sound(Settings *settings, QObject *parent = nullptr, const QString &player = {}, const QString &cacheDir = {});

    bool available() const { return !m_player.isEmpty() && m_problem.isEmpty(); }
    QString problem() const { return m_problem; }
    Q_INVOKABLE void play(const QString &name);

private:
    Settings *m_settings;
    QString m_player;
    QString m_dir;
    QString m_problem;
};
