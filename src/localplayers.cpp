#include "localplayers.h"

#include <QSqlQuery>
#include <QUuid>

#include "store.h"

LocalPlayers::LocalPlayers(Store *store, const QString &current, QObject *parent)
    : QObject(parent), m_store(store), m_current(current) {
    QSqlQuery q(m_store->database());
    q.exec("CREATE TABLE IF NOT EXISTS players (id TEXT PRIMARY KEY, name TEXT NOT NULL, colour INTEGER,"
           " created_at TEXT DEFAULT CURRENT_TIMESTAMP)");
    load();
}

void LocalPlayers::load() {
    m_players.clear();
    QSqlQuery q(m_store->database());
    if (q.exec("SELECT id, name, colour FROM players ORDER BY created_at, name"))
        while (q.next())
            m_players << Player{q.value(0).toString(), q.value(1).toString(), q.value(2).toInt()};
}

Player LocalPlayers::currentPlayer() const {
    for (const auto &p : m_players)
        if (p.id == m_current)
            return p;
    return m_players.isEmpty() ? Player{} : m_players.first();
}

void LocalPlayers::selectPlayer(const QString &id) {
    if (id == m_current)
        return;
    m_current = id;
    emit changed();
    emit currentChanged(currentId());
}

QVariantList LocalPlayers::list() const {
    QVariantList out;
    for (const auto &p : m_players)
        out << QVariantMap{{"id", p.id}, {"name", p.name}, {"colour", p.colour}};
    return out;
}

QString LocalPlayers::add(const QString &name) {
    const QString trimmed = name.simplified().left(40);
    if (trimmed.isEmpty())
        return {};
    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    QSqlQuery q(m_store->database());
    q.prepare("INSERT INTO players (id, name, colour) VALUES (?, ?, ?)");
    q.addBindValue(id);
    q.addBindValue(trimmed);
    q.addBindValue(int(m_players.size() % 6));
    if (!q.exec())
        return {};
    load();
    m_current = id;
    emit changed();
    emit currentChanged(id);
    return id;
}

bool LocalPlayers::rename(const QString &id, const QString &name) {
    const QString trimmed = name.simplified().left(40);
    if (trimmed.isEmpty())
        return false;
    QSqlQuery q(m_store->database());
    q.prepare("UPDATE players SET name = ? WHERE id = ?");
    q.addBindValue(trimmed);
    q.addBindValue(id);
    if (!q.exec())
        return false;
    load();
    emit changed();
    return true;
}

void LocalPlayers::remove(const QString &id) {
    m_store->deleteRunsFor(id);
    QSqlQuery q(m_store->database());
    q.prepare("DELETE FROM players WHERE id = ?");
    q.addBindValue(id);
    q.exec();
    load();
    const bool wasCurrent = id == m_current;
    if (wasCurrent)
        m_current = m_players.isEmpty() ? QString() : m_players.first().id;
    emit changed();
    if (wasCurrent)
        emit currentChanged(m_current);
}

int LocalPlayers::runCount(const QString &id) const {
    QSqlQuery q(m_store->database());
    q.prepare("SELECT COUNT(*) FROM runs WHERE player_id = ? AND practice = 0");
    q.addBindValue(id);
    return q.exec() && q.next() ? q.value(0).toInt() : 0;
}

void LocalPlayers::event(const QVariantMap &event) {
    const QString player = currentId();
    if (!player.isEmpty())
        m_store->addEvent(player, event);
}

qint64 LocalPlayers::runFinished(const RunRecord &run) {
    return m_store->addRun(run);
}
