#pragma once

#include <QObject>
#include <QPointer>
#include <QVariantList>
#include <QVariantMap>

#include "quizsession.h"
#include "records.h"

class GeoData;
class PlayerProvider;
class ProgressSink;

class Settings;
class Sound;
class Store;

// What QML asks of the app: facts about places, search, quizzes and their
// results, and history. Exposed as `app`.
class App : public QObject {
    Q_OBJECT
    Q_PROPERTY(QObject *quiz READ quiz NOTIFY quizChanged)
    Q_PROPERTY(QVariantMap result READ result NOTIFY resultChanged)
    Q_PROPERTY(int namesRevision READ namesRevision NOTIFY namesChanged)
    Q_PROPERTY(QVariantMap startup READ startup CONSTANT)
    Q_PROPERTY(QString problem READ problem CONSTANT)
    Q_PROPERTY(QString version READ version CONSTANT)

public:
    App(GeoData *geo, Store *store, PlayerProvider *players, ProgressSink *sink, Sound *sound, Settings *settings,
        QObject *parent = nullptr);

    QObject *quiz() const;
    QuizSession *session() const { return m_quiz; }
    QVariantMap result() const { return m_result; }
    int namesRevision() const { return m_namesRevision; }
    QVariantMap startup() const { return m_startup; }
    void setStartup(const QVariantMap &startup) { m_startup = startup; }
    QString problem() const { return m_problem; }
    void setProblem(const QString &problem) { m_problem = problem; }
    QString version() const;

    void setLanguage(const QString &code);

    Q_INVOKABLE QVariantMap place(const QString &id) const;
    Q_INVOKABLE QVariantList search(const QString &text) const;
    Q_INVOKABLE QVariantList regions() const;
    Q_INVOKABLE QString regionName(const QString &key) const;
    Q_INVOKABLE QString promptName(const QString &key) const;
    Q_INVOKABLE QString modeName(bool hard, bool sticky) const;
    Q_INVOKABLE int poolSize(const QString &region, const QString &prompt) const;
    Q_INVOKABLE bool inRegion(const QString &id, const QString &region) const;

    Q_INVOKABLE void startQuiz(const QVariantMap &config);
    Q_INVOKABLE void quitQuiz();
    Q_INVOKABLE void playAgain();
    Q_INVOKABLE void practiseMissed();

    Q_INVOKABLE QVariantList history(const QString &player, const QString &region = {}, const QString &prompt = {}) const;
    Q_INVOKABLE QVariantList trend(const QString &player, const QString &region, const QString &prompt) const;
    Q_INVOKABLE QString formatDuration(qint64 ms) const;
    Q_INVOKABLE QString formatDay(const QDateTime &when) const;

signals:
    void quizChanged();
    void resultChanged();
    void namesChanged();
    void quizFinished();

private:
    void onFinished();
    QString currencyName(const QString &code) const;

    GeoData *m_geo;
    Store *m_store;
    PlayerProvider *m_players;
    ProgressSink *m_sink;
    Sound *m_sound;
    Settings *m_settings;
    QPointer<QuizSession> m_quiz;
    QuizConfig m_lastConfig;
    QVariantMap m_result;
    QVariantMap m_startup;
    QString m_problem;
    int m_namesRevision = 0;
};
