#pragma once

#include <QDateTime>
#include <QHash>
#include <QString>
#include <QStringList>
#include <QVariantMap>
#include <QVector>

// What a quiz asks. Prompt kinds:
//   country        find the country by its name
//   capital        find the country by its capital
//   flag           find the country by its flag
//   currency-find  find a country that uses a currency
//   currency-pick  pick the currency of a highlighted country
//   water          find an ocean or sea
struct QuizConfig {
    QString region = QStringLiteral("world");
    QString prompt = QStringLiteral("country");
    bool hard = false;
    bool sticky = true;
    QString view = QStringLiteral("map");
    QStringList only;   // practice: just these items

    bool practice() const { return !only.isEmpty(); }

    // The skill this quiz is evidence for, in the shape OmaEdu's draft asks
    // apps to tag what they teach. One table, so the ids can be swapped for
    // the hub's skill graph later.
    QString skill() const {
        static const QHash<QString, QString> kinds = {
            {"country", "geo.locate.country-name"}, {"capital", "geo.locate.capital"},
            {"flag", "geo.locate.flag"}, {"currency-find", "geo.locate.currency"},
            {"currency-pick", "geo.identify.currency"}, {"water", "geo.locate.water"},
        };
        return kinds.value(prompt, "geo.locate." + prompt) + "." + region;
    }

    static QuizConfig fromMap(const QVariantMap &m) {
        QuizConfig c;
        c.region = m.value("region", c.region).toString();
        c.prompt = m.value("prompt", c.prompt).toString();
        c.hard = m.value("hard", c.hard).toBool();
        c.sticky = m.value("sticky", c.sticky).toBool();
        c.view = m.value("view", c.view).toString();
        c.only = m.value("only").toStringList();
        if (c.prompt == "water")
            c.region = "water";
        if (c.region == "water")
            c.prompt = "water";
        return c;
    }
    QVariantMap toMap() const {
        return {{"region", region}, {"prompt", prompt}, {"hard", hard}, {"sticky", sticky}, {"view", view}, {"only", only}};
    }
};

// One question of a run.
struct ItemResult {
    QString item;           // a place id, or "currency:EUR"
    int wrongAttempts = 0;
    bool hinted = false;
    bool revealed = false;
    qint64 ms = 0;          // focused time spent on it
};

struct RunRecord {
    qint64 id = 0;
    QString player;
    QDateTime startedAt;
    qint64 durationMs = 0;
    QString region, prompt, view;
    bool hard = false, sticky = true, practice = false;
    int score = 0, total = 0, hintsUsed = 0, bestStreak = 0;
    QVector<ItemResult> items;

    int percent() const { return total > 0 ? int(score * 100.0 / total + 0.5) : 0; }
};
