#pragma once

#include <QCoreApplication>
#include <QString>
#include <QVector>

class GeoData;

// Hints are written from the data rather than by hand, so every one of the
// ~250 places has one and none can drift out of date. A hint narrows the
// search; it never names the answer.
class Hints {
    Q_DECLARE_TR_FUNCTIONS(Hints)

public:
    static QString forPlace(const GeoData &geo, int index, const QString &prompt);
    static QString forCurrency(const GeoData &geo, const QString &code, const QVector<int> &users);
    static QString population(qint64 people);
};
