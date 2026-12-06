#pragma once

#include <QObject>
#include <QVariantList>

#include "players.h"

class Store;

// Phase 1 players: a name, a colour and a score history on this computer.
// Deliberately basic, and deliberately the only code that knows about
// local accounts, so it can be deleted when OmaEdu arrives (see players.h).
class LocalPlayers : public QObject, public PlayerProvider, public ProgressSink {
    Q_OBJECT
    Q_PROPERTY(QVariantList list READ list NOTIFY changed)
    Q_PROPERTY(QString currentId READ currentId NOTIFY changed)
    Q_PROPERTY(QString currentName READ currentName NOTIFY changed)
    Q_PROPERTY(int currentColour READ currentColour NOTIFY changed)
    Q_PROPERTY(bool canManage READ canManage CONSTANT)

public:
    LocalPlayers(Store *store, const QString &current, QObject *parent = nullptr);

    QVector<Player> allPlayers() const override { return m_players; }
    Player currentPlayer() const override;
    void selectPlayer(const QString &id) override;
    void event(const QVariantMap &event) override;
    qint64 runFinished(const RunRecord &run) override;

    QVariantList list() const;
    QString currentId() const { return currentPlayer().id; }
    QString currentName() const { return currentPlayer().name; }
    int currentColour() const { return currentPlayer().colour; }
    bool canManage() const { return true; }

    Q_INVOKABLE QString add(const QString &name);
    Q_INVOKABLE bool rename(const QString &id, const QString &name);
    Q_INVOKABLE void remove(const QString &id);
    Q_INVOKABLE void setCurrent(const QString &id) { selectPlayer(id); }
    Q_INVOKABLE int runCount(const QString &id) const;

signals:
    void changed();
    void currentChanged(const QString &id);

private:
    void load();

    Store *m_store;
    QVector<Player> m_players;
    QString m_current;
};
