#pragma once

#include <QSqlDatabase>
#include <QString>
#include <QVariantMap>
#include <QVector>

#include "records.h"

// Quiz runs, their per-question results and learning events, in SQLite at
// ~/.local/share/whereintheworld/whereintheworld.db. Players are not here:
// a run names its player by id, and who those ids belong to is the
// PlayerProvider's business (see players.h).
class Store {
public:
    explicit Store(const QString &connectionName = QStringLiteral("whereintheworld"));
    ~Store();

    bool open(const QString &path, QString *error = nullptr);
    bool isOpen() const { return m_db.isOpen(); }
    QSqlDatabase database() const { return m_db; }

    qint64 addRun(const RunRecord &run);
    // Newest first. Empty filters match everything.
    QVector<RunRecord> runs(const QString &player, const QString &region = {}, const QString &prompt = {},
                            int limit = 500, bool withItems = false) const;
    // The best percent before a run, for "personal best"; -1 when there is none.
    int bestPercent(const QString &player, const QString &region, const QString &prompt, bool hard, qint64 beforeId) const;
    void deleteRunsFor(const QString &player);
    void addEvent(const QString &player, const QVariantMap &event);
    int eventCount(const QString &player) const;

private:
    QString m_name;
    QSqlDatabase m_db;
};
