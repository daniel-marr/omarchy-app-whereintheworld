#include "store.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSqlError>
#include <QSqlQuery>

Store::Store(const QString &connectionName) : m_name(connectionName) {}

Store::~Store() {
    if (m_db.isValid()) {
        m_db.close();
        m_db = QSqlDatabase();
        QSqlDatabase::removeDatabase(m_name);
    }
}

bool Store::open(const QString &path, QString *error) {
    auto fail = [&](const QString &message) {
        if (error)
            *error = message;
        return false;
    };
    if (!QDir().mkpath(QFileInfo(path).absolutePath()))
        return fail(QStringLiteral("Can't create %1").arg(QFileInfo(path).absolutePath()));
    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_name);
    if (!m_db.isValid())
        return fail(QStringLiteral("Qt's SQLite driver is missing"));
    m_db.setDatabaseName(path);
    if (!m_db.open())
        return fail(m_db.lastError().text());

    QSqlQuery q(m_db);
    const char *schema[] = {
        "PRAGMA journal_mode=WAL",
        "CREATE TABLE IF NOT EXISTS runs ("
        " id INTEGER PRIMARY KEY, player_id TEXT NOT NULL, started_at TEXT NOT NULL, duration_ms INTEGER,"
        " region TEXT, prompt TEXT, difficulty TEXT, sticky INTEGER, view TEXT, practice INTEGER,"
        " score INTEGER, total INTEGER, hints_used INTEGER, best_streak INTEGER)",
        "CREATE INDEX IF NOT EXISTS runs_player ON runs(player_id, region, prompt)",
        "CREATE TABLE IF NOT EXISTS run_items ("
        " run_id INTEGER NOT NULL REFERENCES runs(id) ON DELETE CASCADE, item TEXT NOT NULL,"
        " wrong_attempts INTEGER, hinted INTEGER, revealed INTEGER, ms INTEGER)",
        "CREATE INDEX IF NOT EXISTS run_items_run ON run_items(run_id)",
        // The local learning log, in the shape OmaEdu's hub will want.
        "CREATE TABLE IF NOT EXISTS events ("
        " id INTEGER PRIMARY KEY, player_id TEXT NOT NULL, at TEXT NOT NULL, type TEXT NOT NULL,"
        " skill TEXT, item TEXT, payload TEXT)",
    };
    for (const char *sql : schema)
        if (!q.exec(QString::fromLatin1(sql)))
            return fail(q.lastError().text());
    return true;
}

qint64 Store::addRun(const RunRecord &run) {
    if (!m_db.isOpen())
        return 0;
    m_db.transaction();
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO runs (player_id, started_at, duration_ms, region, prompt, difficulty, sticky, view, practice,"
              " score, total, hints_used, best_streak) VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?)");
    for (const QVariant &v : QVariantList{run.player, run.startedAt.toUTC().toString(Qt::ISODate), run.durationMs, run.region,
                                          run.prompt, run.hard ? "hard" : "soft", run.sticky, run.view, run.practice,
                                          run.score, run.total, run.hintsUsed, run.bestStreak})
        q.addBindValue(v);
    if (!q.exec()) {
        m_db.rollback();
        return 0;
    }
    const qint64 id = q.lastInsertId().toLongLong();
    QSqlQuery item(m_db);
    item.prepare("INSERT INTO run_items (run_id, item, wrong_attempts, hinted, revealed, ms) VALUES (?,?,?,?,?,?)");
    for (const auto &r : run.items) {
        item.addBindValue(id);
        item.addBindValue(r.item);
        item.addBindValue(r.wrongAttempts);
        item.addBindValue(r.hinted);
        item.addBindValue(r.revealed);
        item.addBindValue(r.ms);
        if (!item.exec()) {
            m_db.rollback();
            return 0;
        }
    }
    m_db.commit();
    return id;
}

QVector<RunRecord> Store::runs(const QString &player, const QString &region, const QString &prompt, int limit,
                               bool withItems) const {
    QVector<RunRecord> out;
    if (!m_db.isOpen())
        return out;
    QSqlQuery q(m_db);
    q.prepare("SELECT id, player_id, started_at, duration_ms, region, prompt, difficulty, sticky, view, practice,"
              " score, total, hints_used, best_streak FROM runs"
              " WHERE player_id = ? AND (? = '' OR region = ?) AND (? = '' OR prompt = ?)"
              " ORDER BY started_at DESC, id DESC LIMIT ?");
    q.addBindValue(player);
    q.addBindValue(region);
    q.addBindValue(region);
    q.addBindValue(prompt);
    q.addBindValue(prompt);
    q.addBindValue(limit);
    if (!q.exec())
        return out;
    while (q.next()) {
        RunRecord r;
        r.id = q.value(0).toLongLong();
        r.player = q.value(1).toString();
        r.startedAt = QDateTime::fromString(q.value(2).toString(), Qt::ISODate);
        r.durationMs = q.value(3).toLongLong();
        r.region = q.value(4).toString();
        r.prompt = q.value(5).toString();
        r.hard = q.value(6).toString() == "hard";
        r.sticky = q.value(7).toBool();
        r.view = q.value(8).toString();
        r.practice = q.value(9).toBool();
        r.score = q.value(10).toInt();
        r.total = q.value(11).toInt();
        r.hintsUsed = q.value(12).toInt();
        r.bestStreak = q.value(13).toInt();
        out << r;
    }
    if (withItems) {
        QSqlQuery items(m_db);
        items.prepare("SELECT item, wrong_attempts, hinted, revealed, ms FROM run_items WHERE run_id = ? ORDER BY rowid");
        for (auto &r : out) {
            items.addBindValue(r.id);
            if (!items.exec())
                continue;
            while (items.next())
                r.items << ItemResult{items.value(0).toString(), items.value(1).toInt(), items.value(2).toBool(),
                                      items.value(3).toBool(), items.value(4).toLongLong()};
        }
    }
    return out;
}

int Store::bestPercent(const QString &player, const QString &region, const QString &prompt, bool hard, qint64 beforeId) const {
    QSqlQuery q(m_db);
    q.prepare("SELECT MAX(score * 100.0 / total) FROM runs WHERE player_id = ? AND region = ? AND prompt = ?"
              " AND difficulty = ? AND practice = 0 AND total > 0 AND id < ?");
    q.addBindValue(player);
    q.addBindValue(region);
    q.addBindValue(prompt);
    q.addBindValue(hard ? "hard" : "soft");
    q.addBindValue(beforeId);
    if (!q.exec() || !q.next() || q.value(0).isNull())
        return -1;
    return int(q.value(0).toDouble() + 0.5);
}

void Store::deleteRunsFor(const QString &player) {
    QSqlQuery q(m_db);
    m_db.transaction();
    q.prepare("DELETE FROM run_items WHERE run_id IN (SELECT id FROM runs WHERE player_id = ?)");
    q.addBindValue(player);
    q.exec();
    q.prepare("DELETE FROM runs WHERE player_id = ?");
    q.addBindValue(player);
    q.exec();
    q.prepare("DELETE FROM events WHERE player_id = ?");
    q.addBindValue(player);
    q.exec();
    m_db.commit();
}

void Store::addEvent(const QString &player, const QVariantMap &event) {
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO events (player_id, at, type, skill, item, payload) VALUES (?,?,?,?,?,?)");
    q.addBindValue(player);
    q.addBindValue(event.value("at").toString());
    q.addBindValue(event.value("type").toString());
    q.addBindValue(event.value("skill").toString());
    q.addBindValue(event.value("item").toString());
    q.addBindValue(QString::fromUtf8(QJsonDocument(QJsonObject::fromVariantMap(event)).toJson(QJsonDocument::Compact)));
    q.exec();
}

int Store::eventCount(const QString &player) const {
    QSqlQuery q(m_db);
    q.prepare("SELECT COUNT(*) FROM events WHERE player_id = ?");
    q.addBindValue(player);
    return q.exec() && q.next() ? q.value(0).toInt() : 0;
}
