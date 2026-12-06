#include "hints.h"

#include <QHash>
#include <QLocale>

#include "geodata.h"

namespace {

// The part of the world a place is in, unless that names the place itself
// ("Australia and New Zealand"), in which case the continent.
QString subregion(const Place &p) {
    if (!p.subregion.contains(p.name))
        return QCoreApplication::translate("Subregion", p.subregion.toUtf8().constData());
    static const QHash<QString, const char *> continents = {
        {"africa", QT_TRANSLATE_NOOP("Hints", "Africa")}, {"asia", QT_TRANSLATE_NOOP("Hints", "Asia")},
        {"europe", QT_TRANSLATE_NOOP("Hints", "Europe")}, {"north-america", QT_TRANSLATE_NOOP("Hints", "North America")},
        {"south-america", QT_TRANSLATE_NOOP("Hints", "South America")}, {"oceania", QT_TRANSLATE_NOOP("Hints", "Oceania")},
    };
    return Hints::tr(continents.value(p.regions.value(0), "the world"));
}

QString neighbours(const GeoData &geo, const Place &p) {
    QStringList names;
    for (const auto &id : p.borders)
        if (const QString name = geo.name(id); !name.isEmpty())
            names << name;
    if (names.isEmpty())
        return Hints::tr("It has no land borders.");
    if (names.size() == 1)
        return Hints::tr("It borders %1.").arg(names.first());
    if (names.size() == 2)
        return Hints::tr("It borders %1 and %2.").arg(names[0], names[1]);
    if (names.size() == 3)
        return Hints::tr("It borders %1, %2 and %3.").arg(names[0], names[1], names[2]);
    // Naming ten neighbours is more noise than help.
    return Hints::tr("It has %n neighbours, including %1 and %2.", nullptr, int(names.size())).arg(names[0], names[1]);
}

} // namespace

QString Hints::population(qint64 people) {
    const QLocale locale;
    if (people >= 1000000) {
        const double millions = people / 1e6;
        return tr("About %1 million people live there.").arg(locale.toString(millions, 'f', millions >= 10 ? 0 : 1));
    }
    if (people >= 1000)
        return tr("About %1 thousand people live there.").arg(locale.toString(qRound(people / 1000.0)));
    return tr("About %1 people live there.").arg(locale.toString(people));
}

QString Hints::forPlace(const GeoData &geo, int index, const QString &prompt) {
    const Place &p = geo.place(index);
    if (p.isWater())
        return QCoreApplication::translate("WaterFact", p.fact.toUtf8().constData());

    QStringList sentences;
    sentences << tr("It's in %1.").arg(subregion(p)) << neighbours(geo, p);
    if (p.population > 0)
        sentences << population(p.population);
    // The flag quiz shows no name at all, so the capital is a fair clue there.
    // In the capital quiz it is the question, and in the others it would
    // give the country away to anyone who knows capitals.
    if (prompt == "flag" && !p.capitals.isEmpty())
        sentences << tr("Its capital is %1.").arg(p.capitals.first());
    if (prompt == "currency-pick" && !p.currencies.isEmpty() && !p.currencies.first().symbol.isEmpty()) {
        sentences.clear();
        sentences << tr("Its symbol is %1.").arg(p.currencies.first().symbol);
        int shared = 0;
        for (const auto &other : geo.places())
            if (other.kind == Place::Country && &other != &p)
                for (const auto &c : other.currencies)
                    if (c.code == p.currencies.first().code)
                        ++shared;
        if (shared > 0)
            sentences << tr("%n other countries use it too.", nullptr, shared);
    }
    return sentences.join(' ');
}

QString Hints::forCurrency(const GeoData &geo, const QString &code, const QVector<int> &users) {
    QStringList sentences;
    if (users.size() > 1)
        sentences << tr("%n countries here use it.", nullptr, int(users.size()));
    if (!users.isEmpty()) {
        const Place &p = geo.place(users.first());
        sentences << (users.size() > 1 ? tr("One of them is in %1.") : tr("It's used in %1.")).arg(subregion(p));
        if (users.size() == 1)
            sentences << neighbours(geo, p);
    }
    Q_UNUSED(code);
    return sentences.join(' ');
}
