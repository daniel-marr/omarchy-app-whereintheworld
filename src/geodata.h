#pragma once

#include <QHash>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <QStringList>
#include <QVector>

struct Currency {
    QString code;
    QString name;
    QString symbol;
};

// A country or a body of water. Index 0 is "land": shapes that belong to no
// place (Siachen, the Indian Ocean territories), drawn but never answers.
struct Place {
    enum Kind { Land, Country, Ocean, Sea };
    QString id;
    Kind kind = Land;
    QString name;        // English; GeoData::name() gives the display name
    QString official;
    QString cca2;
    QStringList capitals;
    QStringList regions;
    QString subregion;
    qint64 population = -1;
    double area = -1;
    QVector<Currency> currencies;
    QStringList borders;
    bool unMember = false;
    bool independent = false;
    bool quiz = false;
    int colour = 0;
    QPointF label;       // lon, lat
    QRectF bbox;         // x = west, y = south, in degrees
    double size = 0;     // square degrees
    QString fact;

    bool isWater() const { return kind == Ocean || kind == Sea; }
    bool inRegion(const QString &region) const;
};

// Places, triangles, border lines and hit-test rings, all from the files the
// data build compiles in. Loaded once; everything else reads it.
class GeoData {
public:
    bool load(const QString &placesPath = ":/data/places.json", const QString &meshPath = ":/data/world.bin",
              QString *error = nullptr);

    int count() const { return m_places.size(); }
    const Place &place(int index) const { return m_places.at(index); }
    const QVector<Place> &places() const { return m_places; }
    int indexOf(const QString &id) const { return m_index.value(id, -1); }

    // Display names follow the Omarchy language where the data has a name for
    // it, and English otherwise.
    QString name(int index) const;
    QString name(const QString &id) const { const int i = indexOf(id); return i < 0 ? QString() : name(i); }
    void setLanguage(const QString &code, const QString &catalogDirectory = ":/i18n/places");

    // The place under a point, or -1. Water layers answer with water bodies,
    // land layers with countries.
    int hit(double lon, double lat, bool water) const;

    // Places in a quiz region: a continent key, "world", or "water".
    QVector<int> regionPlaces(const QString &region, bool quizOnly = true) const;

    // Triangles: lon/lat per vertex, the longitude of the centre of the cell
    // the vertex was cut into (so seams wrap per cell), and its place.
    QVector<float> meshLonLat;
    QVector<float> meshCellLon;
    QVector<quint16> meshPlace;
    QVector<quint32> triangles;   // three per triangle; water triangles come first
    int waterTriangles = 0;

    // Border lines: land borders and coasts first, then water outlines.
    QVector<float> lineLonLat;
    QVector<quint32> segments;    // two per segment
    int waterSegmentStart = 0;

private:
    static bool inRing(const QVector<float> &ring, double lon, double lat);
    bool inPlace(int index, double lon, double lat) const;

    QVector<Place> m_places;
    QHash<QString, int> m_index;
    QHash<QString, QString> m_names;
    // Per place: polygons, each an outer ring then holes, as lon/lat pairs.
    QVector<QVector<QVector<QVector<float>>>> m_rings;
};
