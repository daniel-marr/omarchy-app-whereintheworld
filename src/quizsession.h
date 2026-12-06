#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QRandomGenerator>
#include <QTimer>
#include <QVariantList>
#include <QVector>

#include "records.h"

class GeoData;

// One quiz run. Knows nothing about maps: it is given places, asks about
// them one at a time, and is told which place was clicked (submit) or which
// answer was picked (choose).
//
// The rules carried over from the first version: a wrong answer is a retry,
// never a skip; the score counts answers right first time; Soft gives hints
// on request and reveals the answer after two misses; Sticky keeps found
// places marked for the rest of the run.
class QuizSession : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString region READ region CONSTANT)
    Q_PROPERTY(QString prompt READ prompt CONSTANT)
    Q_PROPERTY(bool hard READ hard CONSTANT)
    Q_PROPERTY(bool sticky READ sticky CONSTANT)
    Q_PROPERTY(bool practice READ practice CONSTANT)
    Q_PROPERTY(QString view READ view CONSTANT)
    Q_PROPERTY(QStringList scopeIds READ scopeIds CONSTANT)

    Q_PROPERTY(QString promptText READ promptText NOTIFY changed)
    Q_PROPERTY(QString promptFlag READ promptFlag NOTIFY changed)
    Q_PROPERTY(QString targetId READ targetId NOTIFY changed)
    Q_PROPERTY(QStringList choices READ choices NOTIFY changed)
    Q_PROPERTY(int revealChoice READ revealChoice NOTIFY changed)
    Q_PROPERTY(int wrongChoice READ wrongChoice NOTIFY changed)

    Q_PROPERTY(int index READ index NOTIFY changed)
    Q_PROPERTY(int total READ total CONSTANT)
    Q_PROPERTY(int firstTry READ firstTry NOTIFY changed)
    Q_PROPERTY(int streak READ streak NOTIFY changed)
    Q_PROPERTY(int bestStreak READ bestStreak NOTIFY changed)
    Q_PROPERTY(int hintsUsed READ hintsUsed NOTIFY changed)
    Q_PROPERTY(int wrongOnCurrent READ wrongOnCurrent NOTIFY changed)

    Q_PROPERTY(QString hint READ hint NOTIFY changed)
    Q_PROPERTY(bool hintShown READ hintShown NOTIFY changed)
    Q_PROPERTY(QString revealId READ revealId NOTIFY changed)
    Q_PROPERTY(QString feedback READ feedback NOTIFY changed)
    Q_PROPERTY(QString feedbackText READ feedbackText NOTIFY changed)
    Q_PROPERTY(QStringList foundIds READ foundIds NOTIFY changed)
    Q_PROPERTY(bool finished READ finished NOTIFY finishedChanged)
    Q_PROPERTY(qint64 elapsedMs READ elapsedMs NOTIFY elapsedChanged)
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)

public:
    // A seed of 0 shuffles randomly; tests pass a fixed one.
    QuizSession(const GeoData *geo, const QuizConfig &config, QObject *parent = nullptr, quint32 seed = 0);

    const QuizConfig &config() const { return m_config; }
    QString region() const { return m_config.region; }
    QString prompt() const { return m_config.prompt; }
    bool hard() const { return m_config.hard; }
    bool sticky() const { return m_config.sticky; }
    bool practice() const { return m_config.practice(); }
    QString view() const { return m_config.view; }
    QStringList scopeIds() const { return m_scopeIds; }

    QString promptText() const;
    QString promptFlag() const;
    QString targetId() const;
    QStringList choices() const { return m_choices; }
    int revealChoice() const { return m_revealChoice; }
    int wrongChoice() const { return m_wrongChoice; }

    int index() const { return m_index; }
    int total() const { return m_items.size(); }
    int firstTry() const { return m_firstTry; }
    int streak() const { return m_streak; }
    int bestStreak() const { return m_bestStreak; }
    int hintsUsed() const { return m_hintsUsed; }
    int wrongOnCurrent() const { return m_wrong; }

    QString hint() const { return m_hintShown ? m_hint : QString(); }
    bool hintShown() const { return m_hintShown; }
    QString revealId() const { return m_revealId; }
    QString feedback() const { return m_feedback; }
    QString feedbackText() const { return m_feedbackText; }
    QStringList foundIds() const { return m_foundIds; }
    bool finished() const { return m_finished; }
    qint64 elapsedMs() const { return m_elapsed; }
    bool active() const { return m_active; }
    void setActive(bool active);

    const QVector<ItemResult> &results() const { return m_results; }
    QDateTime startedAt() const { return m_startedAt; }
    // How long the answer stays on screen before the next question; tests
    // set it to zero.
    void setAdvanceDelay(int ms) { m_advance.setInterval(ms); }

    Q_INVOKABLE void submit(const QString &placeId);
    Q_INVOKABLE void choose(int choice);
    Q_INVOKABLE void showHint();
    // Any input keeps the clock running; it stops after 30 s of nothing.
    Q_INVOKABLE void noteActivity();
    // Ends the run as it stands, for tests and for an agent driving the app.
    void finishNow();

signals:
    void changed();
    void finishedChanged();
    void elapsedChanged();
    void activeChanged();
    void answered(bool correct, const QString &placeId);
    // OmaEdu-shaped learning events: started, attempted, struggled,
    // completed and mastered.
    void learningEvent(const QVariantMap &event);

private:
    struct Item {
        QString id;              // place id or "currency:CODE"
        QVector<int> answers;    // place indexes that count as right
        int place = -1;          // the place asked about, when there is one
        QString currency;
    };

    void buildItems(quint32 seed);
    void begin();
    void prepareChoices();
    void correct(const QStringList &ids);
    void wrong(const QString &placeId);
    void advance();
    void finish();
    void emitEvent(const QString &type, const QVariantMap &extra = {});
    void tick();
    QString itemName(const Item &item) const;

    const GeoData *m_geo;
    QuizConfig m_config;
    QVector<Item> m_items;
    QStringList m_scopeIds;
    QRandomGenerator m_random;
    QDateTime m_startedAt;

    int m_index = 0;
    int m_wrong = 0;
    int m_firstTry = 0, m_streak = 0, m_bestStreak = 0, m_hintsUsed = 0;
    bool m_hintShown = false, m_struggled = false, m_locked = false, m_finished = false, m_announced = false;
    QString m_hint, m_revealId, m_feedback, m_feedbackText;
    QStringList m_choices;
    QString m_rightChoice;
    int m_revealChoice = -1, m_wrongChoice = -1;
    QStringList m_foundIds;
    QVector<ItemResult> m_results;
    qint64 m_itemStart = 0;

    bool m_active = true;
    qint64 m_elapsed = 0;
    QElapsedTimer m_clock, m_sinceActivity;
    QTimer m_ticker, m_advance;
};
