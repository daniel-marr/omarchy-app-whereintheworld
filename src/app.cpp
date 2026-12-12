#include "app.h"

#include <QCoreApplication>
#include <QLocale>
#include <QSet>
#include <algorithm>

#include "geodata.h"
#include "hints.h"
#include "players.h"
#include "quizsession.h"
#include "settings.h"
#include "sound.h"
#include "store.h"

namespace {

const char *kRegions[] = {"world", "africa", "asia", "europe", "north-america", "south-america", "oceania", "water"};

// Lower case without accents, so "sao" finds São Tomé and "cote" Côte d'Ivoire.
QString folded(const QString &s) {
    const QString d = s.normalized(QString::NormalizationForm_D);
    QString out;
    out.reserve(d.size());
    for (const QChar c : d)
        if (c.category() != QChar::Mark_NonSpacing)
            out += c.toLower();
    return out;
}

} // namespace

App::App(GeoData *geo, Store *store, PlayerProvider *players, ProgressSink *sink, Sound *sound, Settings *settings,
         QObject *parent)
    : QObject(parent), m_geo(geo), m_store(store), m_players(players), m_sink(sink), m_sound(sound), m_settings(settings) {}

QObject *App::quiz() const {
    return m_quiz.data();
}

QString App::version() const {
    return QCoreApplication::applicationVersion();
}

void App::setLanguage(const QString &code) {
    m_geo->setLanguage(code);
    ++m_namesRevision;
    emit namesChanged();
}

QString App::regionName(const QString &key) const {
    if (key == "world") return tr("World");
    if (key == "africa") return tr("Africa");
    if (key == "asia") return tr("Asia");
    if (key == "europe") return tr("Europe");
    if (key == "north-america") return tr("North America");
    if (key == "south-america") return tr("South America");
    if (key == "oceania") return tr("Oceania");
    if (key == "water") return tr("Oceans and seas");
    if (key == "antarctica") return tr("Antarctica");
    return key;
}

QString App::promptName(const QString &key) const {
    if (key == "country") return tr("Countries");
    if (key == "capital") return tr("Capitals");
    if (key == "flag") return tr("Flags");
    if (key == "currency-find") return tr("Currencies");
    if (key == "currency-pick") return tr("Name the currency");
    if (key == "water") return tr("Oceans and seas");
    return key;
}

QString App::modeName(bool hard, bool sticky) const {
    return hard ? (sticky ? tr("Hard, marked") : tr("Hard")) : (sticky ? tr("Soft, marked") : tr("Soft"));
}

QVariantList App::regions() const {
    QVariantList out;
    for (const char *key : kRegions)
        out << QVariantMap{{"key", QString::fromLatin1(key)}, {"name", regionName(QString::fromLatin1(key))}};
    return out;
}

bool App::inRegion(const QString &id, const QString &region) const {
    const int i = m_geo->indexOf(id);
    return i >= 0 && m_geo->place(i).inRegion(region);
}

QString App::currencyName(const QString &code) const {
    for (const auto &p : m_geo->places())
        for (const auto &c : p.currencies)
            if (c.code == code)
                return c.name;
    return code;
}

QVariantMap App::place(const QString &id) const {
    const int i = m_geo->indexOf(id);
    if (i <= 0)
        return {};
    const Place &p = m_geo->place(i);
    const QLocale locale;
    QVariantMap m{{"id", p.id}, {"name", m_geo->name(i)}, {"official", p.official}, {"water", p.isWater()},
                  {"fact", QCoreApplication::translate("WaterFact", p.fact.toUtf8().constData())}, {"quiz", p.quiz}};
    if (p.isWater()) {
        m.insert("kindName", p.kind == Place::Ocean ? tr("Ocean") : tr("Sea"));
        return m;
    }
    m.insert("flag", p.cca2.isEmpty() ? QString() : "qrc:/flags/" + p.cca2 + ".svg");
    m.insert("capital", p.capitals.join(", "));
    m.insert("region", p.regions.isEmpty() ? QString() : regionName(p.regions.first()));
    m.insert("regionKey", p.regions.value(0));
    m.insert("subregion", QCoreApplication::translate("Subregion", p.subregion.toUtf8().constData()));
    if (p.population > 0) {
        const double millions = p.population / 1e6;
        m.insert("population", p.population >= 1000000
                                   ? tr("About %1 million").arg(locale.toString(millions, 'f', millions >= 10 ? 0 : 1))
                                   : locale.toString(p.population));
    }
    if (p.area > 0)
        m.insert("area", tr("%1 km²").arg(locale.toString(qRound64(p.area))));
    QStringList currencies;
    for (const auto &c : p.currencies)
        currencies << c.name;
    m.insert("currency", currencies.join(", "));
    QStringList borders;
    for (const auto &b : p.borders)
        borders << m_geo->name(b);
    std::sort(borders.begin(), borders.end(), [](const QString &a, const QString &b) { return a.localeAwareCompare(b) < 0; });
    m.insert("borders", borders.join(", "));
    // Status for places that aren't simply UN members. Kosovo and Taiwan are
    // drawn and quizzed like any country, as most geography quizzes do.
    QString status;
    if (!p.unMember) {
        if (p.id == "VAT" || p.id == "PSE")
            status = tr("UN observer state");
        else if (p.id == "UNK" || p.id == "TWN")
            status = tr("Not a UN member state");
        else if (p.id == "GUF")
            status = tr("Overseas region of France");
        else if (!p.regions.contains("antarctica"))
            status = tr("Territory");
    }
    m.insert("status", status);
    return m;
}

QVariantList App::search(const QString &text) const {
    const QString needle = folded(text.trimmed());
    QVariantList out;
    if (needle.isEmpty())
        return out;
    struct Hit { int score; int index; QString detail; };
    QVector<Hit> hits;
    for (int i = 1; i < m_geo->count(); ++i) {
        const Place &p = m_geo->place(i);
        if (p.kind == Place::Land)
            continue;
        const QString name = folded(m_geo->name(i)), english = folded(p.name);
        int score = -1;
        QString detail = p.isWater() ? (p.kind == Place::Ocean ? tr("Ocean") : tr("Sea"))
                                     : regionName(p.regions.value(0));
        if (name.startsWith(needle) || english.startsWith(needle))
            score = 0;
        else if (name.contains(' ' + needle) || english.contains(' ' + needle))
            score = 1;
        else if (name.contains(needle) || english.contains(needle) || folded(p.official).contains(needle))
            score = 3;
        for (const auto &capital : p.capitals) {
            if (score >= 0 && score < 2)
                break;
            const QString c = folded(capital);
            if (c.startsWith(needle) || c.contains(' ' + needle)) {
                score = 2;
                detail = tr("Capital: %1").arg(capital);
            }
        }
        if (score >= 0)
            hits << Hit{score, i, detail};
    }
    std::sort(hits.begin(), hits.end(), [this](const Hit &a, const Hit &b) {
        if (a.score != b.score)
            return a.score < b.score;
        return m_geo->place(a.index).size > m_geo->place(b.index).size;
    });
    for (int n = 0; n < hits.size() && n < 8; ++n) {
        const Place &p = m_geo->place(hits[n].index);
        out << QVariantMap{{"id", p.id}, {"name", m_geo->name(hits[n].index)}, {"detail", hits[n].detail},
                           {"flag", p.cca2.isEmpty() ? QString() : "qrc:/flags/" + p.cca2 + ".svg"}};
    }
    return out;
}

int App::poolSize(const QString &region, const QString &prompt) const {
    const QString r = prompt == "water" ? QStringLiteral("water") : region;
    const QVector<int> pool = m_geo->regionPlaces(r, true);
    if (prompt == "currency-find") {
        QSet<QString> codes;
        for (int i : pool)
            for (const auto &c : m_geo->place(i).currencies)
                codes.insert(c.code);
        return codes.size();
    }
    int n = 0;
    for (int i : pool) {
        const Place &p = m_geo->place(i);
        if (prompt == "capital" && p.capitals.isEmpty()) continue;
        if (prompt == "flag" && p.cca2.isEmpty()) continue;
        if (prompt == "currency-pick" && p.currencies.isEmpty()) continue;
        ++n;
    }
    return n;
}

void App::startQuiz(const QVariantMap &config) {
    if (m_quiz)
        m_quiz->deleteLater();
    m_lastConfig = QuizConfig::fromMap(config);
    if (!m_lastConfig.practice()) {
        m_settings->setHard(m_lastConfig.hard);
        m_settings->setSticky(m_lastConfig.sticky);
        if (m_lastConfig.region != "water") {
            m_settings->setRegion(m_lastConfig.region);
            m_settings->setPrompt(m_lastConfig.prompt);
        }
    }
    m_quiz = new QuizSession(m_geo, m_lastConfig, this);
    connect(m_quiz, &QuizSession::learningEvent, this, [this](const QVariantMap &e) { m_sink->event(e); });
    connect(m_quiz, &QuizSession::answered, this, [this](bool correct) { m_sound->play(correct ? "right" : "wrong"); });
    connect(m_quiz, &QuizSession::finishedChanged, this, &App::onFinished);
    m_result.clear();
    emit resultChanged();
    emit quizChanged();
}

void App::quitQuiz() {
    if (m_quiz)
        m_quiz->deleteLater();
    m_quiz = nullptr;
    emit quizChanged();
}

void App::playAgain() {
    QuizConfig c = m_lastConfig;
    startQuiz(c.toMap());
}

void App::practiseMissed() {
    const QVariantList missed = m_result.value("missed").toList();
    if (missed.isEmpty())
        return;
    QuizConfig c = m_lastConfig;
    c.only.clear();
    for (const auto &m : missed)
        c.only << m.toMap().value("id").toString();
    startQuiz(c.toMap());
}

void App::onFinished() {
    QuizSession *q = m_quiz;
    if (!q || !q->finished())
        return;
    RunRecord run;
    run.player = m_players->currentPlayer().id;
    run.startedAt = q->startedAt();
    run.durationMs = q->elapsedMs();
    run.region = q->region();
    run.prompt = q->prompt();
    run.view = q->view();
    run.hard = q->hard();
    run.sticky = q->sticky();
    run.practice = q->practice();
    run.score = q->firstTry();
    run.total = q->total();
    run.hintsUsed = q->hintsUsed();
    run.bestStreak = q->bestStreak();
    run.items = q->results();
    // A run abandoned part way is not saved; there is nothing to compare.
    const bool complete = run.items.size() == run.total && run.total > 0;
    qint64 id = 0;
    if (complete && !run.player.isEmpty())
        id = m_sink->runFinished(run);

    const int previous = id ? m_store->bestPercent(run.player, run.region, run.prompt, run.hard, id) : -1;
    const bool best = complete && !run.practice && run.percent() > previous && previous >= 0;

    QVariantList missed;
    QVector<ItemResult> sorted = run.items;
    std::stable_sort(sorted.begin(), sorted.end(), [](const ItemResult &a, const ItemResult &b) { return a.wrongAttempts > b.wrongAttempts; });
    for (const auto &r : sorted) {
        if (r.wrongAttempts == 0 && !r.revealed)
            continue;
        QVariantMap m{{"id", r.item}, {"misses", r.wrongAttempts}};
        if (r.item.startsWith("currency:")) {
            m.insert("name", currencyName(r.item.mid(9)));
            m.insert("flag", QString());
        } else {
            const int i = m_geo->indexOf(r.item);
            m.insert("name", m_geo->name(i));
            m.insert("flag", i > 0 && !m_geo->place(i).cca2.isEmpty() ? "qrc:/flags/" + m_geo->place(i).cca2 + ".svg" : QString());
        }
        missed << m;
    }

    m_result = QVariantMap{
        {"complete", complete}, {"saved", id != 0}, {"percent", run.percent()}, {"score", run.score}, {"total", run.total},
        {"durationMs", run.durationMs}, {"duration", formatDuration(run.durationMs)}, {"bestStreak", run.bestStreak},
        {"hintsUsed", run.hintsUsed}, {"personalBest", best}, {"previousBest", previous}, {"practice", run.practice},
        {"region", run.region}, {"prompt", run.prompt}, {"hard", run.hard},
        {"title", QStringLiteral("%1, %2, %3").arg(regionName(run.region), promptName(run.prompt).toLower(),
                                                   modeName(run.hard, run.sticky).toLower())},
        {"missed", missed},
    };
    m_sound->play(best ? "best" : "finished");
    emit resultChanged();
    emit quizFinished();
}

QString App::formatDuration(qint64 ms) const {
    const qint64 s = ms / 1000;
    if (s >= 3600)
        return QStringLiteral("%1:%2:%3").arg(s / 3600).arg((s / 60) % 60, 2, 10, QLatin1Char('0')).arg(s % 60, 2, 10, QLatin1Char('0'));
    return QStringLiteral("%1:%2").arg(s / 60).arg(s % 60, 2, 10, QLatin1Char('0'));
}

QString App::formatDay(const QDateTime &when) const {
    const QDate day = when.toLocalTime().date(), today = QDate::currentDate();
    if (day == today)
        return tr("Today");
    if (day == today.addDays(-1))
        return tr("Yesterday");
    const QLocale locale;
    QString format = locale.dateFormat(QLocale::ShortFormat);
    if (day.year() == today.year()) {
        // Drop the year for this year's dates: "4 Dec" rather than "04/12/2026".
        return locale.toString(day, QStringLiteral("d MMM"));
    }
    return locale.toString(day, format);
}

QVariantList App::history(const QString &player, const QString &region, const QString &prompt) const {
    QVariantList out;
    for (const auto &r : m_store->runs(player, region, prompt)) {
        out << QVariantMap{{"id", r.id}, {"day", formatDay(r.startedAt)}, {"percent", r.percent()}, {"score", r.score},
                           {"total", r.total}, {"duration", formatDuration(r.durationMs)}, {"mode", modeName(r.hard, r.sticky)},
                           {"region", r.region}, {"prompt", r.prompt}, {"regionName", regionName(r.region)},
                           {"promptName", promptName(r.prompt)}, {"practice", r.practice}, {"view", r.view}};
    }
    return out;
}

QVariantList App::trend(const QString &player, const QString &region, const QString &prompt) const {
    QVariantList out;
    const auto runs = m_store->runs(player, region, prompt, 40);
    for (auto it = runs.crbegin(); it != runs.crend(); ++it)
        if (!it->practice)
            out << it->percent();
    while (out.size() > 12)
        out.removeFirst();
    return out;
}
