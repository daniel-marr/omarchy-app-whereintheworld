#pragma once

#include <QString>
#include <QVariantMap>
#include <QVector>

#include "records.h"

// The two seams between this app and whoever owns learners.
//
// Today LocalPlayers (localplayers.h) implements both with a name and a
// colour per player. When OmaEdu's hub exists, an OmaEdu implementation
// takes its place and local players are deleted:
//   1. delete src/localplayers.{h,cpp} and src/PlayerPicker.qml,
//   2. drop the players table (after offering to attach runs to a hub profile),
//   3. remove the Players section from SettingsScreen.qml.
// Only main.cpp may include localplayers.h; a test checks that.

struct Player {
    QString id;
    QString name;
    int colour = 0;   // index into the theme's player palette
};

class PlayerProvider {
public:
    virtual ~PlayerProvider() = default;
    virtual QVector<Player> allPlayers() const = 0;
    virtual Player currentPlayer() const = 0;
    virtual void selectPlayer(const QString &id) = 0;
};

class ProgressSink {
public:
    virtual ~ProgressSink() = default;
    // One OmaEdu-shaped learning event: started, attempted, struggled,
    // completed or mastered.
    virtual void event(const QVariantMap &event) = 0;
    // A finished run. Returns its id.
    virtual qint64 runFinished(const RunRecord &run) = 0;
};
