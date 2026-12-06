#include "quizsession.h"

#include <QCoreApplication>
#include <QMap>
#include <algorithm>

#include "geodata.h"
#include "hints.h"

namespace {
constexpr qint64 kIdleMs = 30000;
}

QuizSession::QuizSession(const GeoData *geo, const QuizConfig &config, QObject *parent, quint32 seed)
    : QObject(parent), m_geo(geo), m_config(config),
      m_random(seed ? seed : QRandomGenerator::global()->generate()),
      m_startedAt(QDateTime::currentDateTimeUtc()) {
    buildItems(seed);

    m_advance.setSingleShot(true);
    m_advance.setInterval(550);
    connect(&m_advance, &QTimer::timeout, this, &QuizSession::advance);

    // Time counts only while the window has focus and someone is playing,
    // which is what OmaEdu's "minutes of focused learning" needs.
    m_clock.start();
    m_sinceActivity.start();
    m_ticker.setInterval(250);
    connect(&m_ticker, &QTimer::timeout, this, &QuizSession::tick);
    m_ticker.start();

    if (m_items.isEmpty()) {
        m_finished = true;
        m_ticker.stop();
        return;
    }
    begin();
    // Sent once listeners are connected, or before the first answer if that
    // comes sooner, so "started" always leads the log.
    QMetaObject::invokeMethod(this, [this] { emitEvent("started"); }, Qt::QueuedConnection);
}

void QuizSession::buildItems(quint32) {
    if (!m_geo)
        return;
    const QVector<int> pool = m_geo->regionPlaces(m_config.region, true);
    for (int i : pool)
        m_scopeIds << m_geo->place(i).id;

    if (m_config.prompt == "currency-find") {
        // A shared currency is asked once, and any country using it is right.
        QMap<QString, QVector<int>> users;
        for (int i : pool)
            for (const auto &c : m_geo->place(i).currencies)
                users[c.code] << i;
        for (auto it = users.cbegin(); it != users.cend(); ++it) {
            Item item;
            item.id = "currency:" + it.key();
            item.currency = it.key();
            item.answers = it.value();
            // The biggest user is the one revealed after two misses.
            std::sort(item.answers.begin(), item.answers.end(),
                      [this](int a, int b) { return m_geo->place(a).size > m_geo->place(b).size; });
            m_items << item;
        }
    } else {
        for (int i : pool) {
            const Place &p = m_geo->place(i);
            if (m_config.prompt == "capital" && p.capitals.isEmpty())
                continue;
            if (m_config.prompt == "flag" && p.cca2.isEmpty())
                continue;
            if (m_config.prompt == "currency-pick" && p.currencies.isEmpty())
                continue;
            m_items << Item{p.id, {i}, i, QString()};
        }
    }
    if (m_config.practice())
        m_items.erase(std::remove_if(m_items.begin(), m_items.end(),
                                     [this](const Item &item) { return !m_config.only.contains(item.id); }),
                      m_items.end());
    std::shuffle(m_items.begin(), m_items.end(), m_random);
}

QString QuizSession::itemName(const Item &item) const {
    if (!item.currency.isEmpty()) {
        for (int i : item.answers)
            for (const auto &c : m_geo->place(i).currencies)
                if (c.code == item.currency)
                    return c.name;
        return item.currency;
    }
    return m_geo->name(item.place);
}

QString QuizSession::promptText() const {
    if (m_finished || m_index >= m_items.size())
        return {};
    const Item &item = m_items.at(m_index);
    if (m_config.prompt == "capital")
        return m_geo->place(item.place).capitals.value(0);
    if (m_config.prompt == "flag")
        return {};
    return itemName(item);
}

QString QuizSession::promptFlag() const {
    if (m_finished || m_index >= m_items.size())
        return {};
    if (m_config.prompt != "flag" && m_config.prompt != "currency-pick")
        return {};
    return "qrc:/flags/" + m_geo->place(m_items.at(m_index).place).cca2 + ".svg";
}

QString QuizSession::targetId() const {
    if (m_config.prompt != "currency-pick" || m_finished || m_index >= m_items.size())
        return {};
    return m_items.at(m_index).id;
}

void QuizSession::begin() {
    m_wrong = 0;
    m_hintShown = false;
    m_struggled = false;
    m_hint.clear();
    m_revealId.clear();
    m_revealChoice = -1;
    m_wrongChoice = -1;
    m_feedback.clear();
    m_feedbackText.clear();
    m_itemStart = m_elapsed;
    if (m_config.prompt == "currency-pick")
        prepareChoices();
    emit changed();
}

// Four currency names: the right one and three used elsewhere in the same
// region, so the wrong ones are plausible.
void QuizSession::prepareChoices() {
    const Place &p = m_geo->place(m_items.at(m_index).place);
    m_rightChoice = p.currencies.first().name;
    QStringList own;
    for (const auto &c : p.currencies)
        own << c.code;
    QStringList near, far;
    for (const auto &other : m_geo->places()) {
        if (other.kind != Place::Country)
            continue;
        const bool sameRegion = !other.regions.isEmpty() && p.regions.contains(other.regions.first());
        for (const auto &c : other.currencies) {
            if (own.contains(c.code) || c.name == m_rightChoice)
                continue;
            QStringList &list = sameRegion ? near : far;
            if (!list.contains(c.name))
                list << c.name;
        }
    }
    std::shuffle(near.begin(), near.end(), m_random);
    std::shuffle(far.begin(), far.end(), m_random);
    m_choices = {m_rightChoice};
    for (const auto &name : near + far) {
        if (m_choices.size() >= 4)
            break;
        if (!m_choices.contains(name))
            m_choices << name;
    }
    std::shuffle(m_choices.begin(), m_choices.end(), m_random);
}

void QuizSession::submit(const QString &placeId) {
    if (m_finished || m_locked || m_config.prompt == "currency-pick")
        return;
    noteActivity();
    const int index = m_geo->indexOf(placeId);
    if (index < 0)
        return;
    const Item &item = m_items.at(m_index);
    if (item.answers.contains(index)) {
        QStringList ids;
        for (int i : item.answers)
            ids << m_geo->place(i).id;
        correct(ids);
    } else {
        wrong(placeId);
    }
}

void QuizSession::choose(int choice) {
    if (m_finished || m_locked || m_config.prompt != "currency-pick" || choice < 0 || choice >= m_choices.size())
        return;
    noteActivity();
    if (m_choices.at(choice) == m_rightChoice) {
        correct({m_items.at(m_index).id});
        return;
    }
    m_wrongChoice = choice;
    ++m_wrong;
    m_streak = 0;
    m_feedback = "wrong";
    m_feedbackText = tr("Not the %1. Try again.").arg(m_choices.at(choice));
    if (!m_config.hard && m_wrong >= 2)
        m_revealChoice = m_choices.indexOf(m_rightChoice);
    emitEvent("attempted", {{"item", m_items.at(m_index).id}, {"correct", false}, {"attempt", m_wrong},
                            {"answer", m_choices.at(choice)}, {"hinted", m_hintShown}});
    if (m_wrong == 2) {
        m_struggled = true;
        emitEvent("struggled", {{"item", m_items.at(m_index).id}});
    }
    emit answered(false, QString());
    emit changed();
}

void QuizSession::correct(const QStringList &ids) {
    const Item &item = m_items.at(m_index);
    ItemResult r;
    r.item = item.id;
    r.wrongAttempts = m_wrong;
    r.hinted = m_hintShown;
    r.revealed = !m_revealId.isEmpty() || m_revealChoice >= 0;
    r.ms = m_elapsed - m_itemStart;
    m_results << r;

    if (m_wrong == 0) {
        ++m_firstTry;
        ++m_streak;
        m_bestStreak = std::max(m_bestStreak, m_streak);
    } else {
        m_streak = 0;
    }
    m_feedback = "right";
    m_feedbackText = m_config.prompt == "currency-pick"
                         ? tr("Right, the %1.").arg(m_rightChoice)
                         : m_config.prompt == "currency-find" ? tr("Right, %1 uses it.").arg(m_geo->name(ids.value(0)))
                                                              : tr("Right, %1.").arg(m_geo->name(ids.value(0)));
    if (m_config.prompt == "currency-find") {
        // Every country using the currency lights up, so the euro shows the
        // whole eurozone.
        for (const auto &id : ids)
            if (!m_foundIds.contains(id))
                m_foundIds << id;
    } else if (!m_foundIds.contains(ids.value(0))) {
        m_foundIds << ids.value(0);
    }
    m_revealId.clear();
    m_locked = true;
    emitEvent("attempted", {{"item", item.id}, {"correct", true}, {"attempt", m_wrong + 1}, {"hinted", m_hintShown},
                            {"item_ms", r.ms}});
    emit answered(true, ids.value(0));
    emit changed();
    m_advance.start();
}

void QuizSession::wrong(const QString &placeId) {
    ++m_wrong;
    m_streak = 0;
    m_feedback = "wrong";
    m_feedbackText = tr("That's %1. Try again.").arg(m_geo->name(placeId));
    const Item &item = m_items.at(m_index);
    if (!m_config.hard && m_wrong >= 2 && m_revealId.isEmpty())
        m_revealId = m_geo->place(item.answers.first()).id;
    emitEvent("attempted", {{"item", item.id}, {"correct", false}, {"attempt", m_wrong}, {"answer", placeId},
                            {"hinted", m_hintShown}});
    if (m_wrong == 2 && !m_struggled) {
        m_struggled = true;
        emitEvent("struggled", {{"item", item.id}});
    }
    emit answered(false, placeId);
    emit changed();
}

void QuizSession::advance() {
    m_locked = false;
    ++m_index;
    if (!m_config.sticky)
        m_foundIds.clear();
    if (m_index >= m_items.size()) {
        finish();
        return;
    }
    begin();
}

void QuizSession::finish() {
    if (m_finished)
        return;
    m_finished = true;
    m_ticker.stop();
    m_advance.stop();
    tick();
    const int percent = total() ? int(m_firstTry * 100.0 / total() + 0.5) : 0;
    emitEvent("completed", {{"score", m_firstTry}, {"total", total()}, {"percent", percent}, {"answered", int(m_results.size())}});
    // The OmaEdu draft counts a skill as mastered at 90% on a rigorous
    // check. Here that is a full Hard run: no hints, no reveals.
    if (m_config.hard && !m_config.practice() && m_results.size() == m_items.size() && percent >= 90)
        emitEvent("mastered", {{"score", m_firstTry}, {"total", total()}, {"percent", percent}});
    emit changed();
    emit finishedChanged();
}

void QuizSession::finishNow() {
    finish();
}

void QuizSession::showHint() {
    if (m_config.hard || m_hintShown || m_finished || m_index >= m_items.size())
        return;
    noteActivity();
    const Item &item = m_items.at(m_index);
    m_hint = item.currency.isEmpty() ? Hints::forPlace(*m_geo, item.place, m_config.prompt)
                                     : Hints::forCurrency(*m_geo, item.currency, item.answers);
    m_hintShown = true;
    ++m_hintsUsed;
    emit changed();
}

void QuizSession::noteActivity() {
    m_sinceActivity.restart();
}

void QuizSession::setActive(bool active) {
    if (active == m_active)
        return;
    tick();
    m_active = active;
    m_clock.restart();
    emit activeChanged();
}

void QuizSession::tick() {
    const qint64 step = m_clock.restart();
    if (m_active && m_sinceActivity.elapsed() < kIdleMs) {
        m_elapsed += step;
        emit elapsedChanged();
    }
}

void QuizSession::emitEvent(const QString &type, const QVariantMap &extra) {
    if (type == "started") {
        if (m_announced)
            return;
        m_announced = true;
    } else if (!m_announced) {
        emitEvent("started");
    }
    QVariantMap e = extra;
    if (type == "started") {
        e.insert("config", m_config.toMap());
        e.insert("total", total());
    }
    e.insert("type", type);
    e.insert("skill", m_config.skill());
    e.insert("at", QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs));
    e.insert("focused_ms", m_elapsed);
    e.insert("practice", m_config.practice());
    emit learningEvent(e);
}
