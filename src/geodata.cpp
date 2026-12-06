#include "geodata.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <cstring>

bool Place::inRegion(const QString &region) const {
    if (region == "water")
        return isWater();
    if (isWater() || kind == Land)
        return false;
    return region == "world" ? !regions.contains("antarctica") : regions.contains(region);
}

namespace {

// Reads the little-endian blocks bin/build-data writes. Every read is bounds
// checked, so a truncated file fails to load instead of crashing.
class Reader {
public:
    explicit Reader(const QByteArray &data) : m_data(data) {}
    bool ok() const { return m_ok; }
    quint32 u32() {
        quint32 v = 0;
        take(&v, 4);
        return v;
    }
    template <typename T> QVector<T> array(qsizetype count) {
        QVector<T> out;
        if (count < 0 || count > (m_data.size() - m_pos) / qsizetype(sizeof(T))) {
            m_ok = false;
            return out;
        }
        out.resize(count);
        take(out.data(), count * sizeof(T));
        return out;
    }
    void align4() { m_pos = (m_pos + 3) & ~qsizetype(3); }
    bool magic(const char *m) {
        if (m_data.size() < 4 || std::memcmp(m_data.constData(), m, 4) != 0)
            return m_ok = false;
        m_pos = 4;
        return true;
    }

private:
    void take(void *out, qsizetype n) {
        if (!m_ok || m_pos + n > m_data.size()) {
            m_ok = false;
            return;
        }
        std::memcpy(out, m_data.constData() + m_pos, n);
        m_pos += n;
    }
    const QByteArray &m_data;
    qsizetype m_pos = 0;
    bool m_ok = true;
};

Place::Kind kindOf(const QString &kind) {
    if (kind == "country") return Place::Country;
    if (kind == "ocean") return Place::Ocean;
    if (kind == "sea") return Place::Sea;
    return Place::Land;
}

QStringList strings(const QJsonValue &v) {
    QStringList out;
    for (const auto &item : v.toArray())
        out << item.toString();
    return out;
}

} // namespace

bool GeoData::load(const QString &placesPath, const QString &meshPath, QString *error) {
    auto fail = [&](const QString &message) {
        if (error)
            *error = message;
        return false;
    };

    QFile placesFile(placesPath);
    if (!placesFile.open(QIODevice::ReadOnly))
        return fail(QStringLiteral("Can't open %1").arg(placesPath));
    const QJsonArray list = QJsonDocument::fromJson(placesFile.readAll()).object().value("places").toArray();
    if (list.isEmpty())
        return fail(QStringLiteral("%1 has no places").arg(placesPath));

    m_places.clear();
    m_index.clear();
    m_places.reserve(list.size());
    for (const auto &value : list) {
        const QJsonObject o = value.toObject();
        Place p;
        p.id = o.value("id").toString();
        p.kind = kindOf(o.value("kind").toString());
        p.name = o.value("name").toString();
        p.official = o.value("official").toString();
        p.cca2 = o.value("cca2").toString();
        p.capitals = strings(o.value("capitals"));
        p.regions = strings(o.value("regions"));
        p.subregion = o.value("subregion").toString();
        p.population = o.value("population").isDouble() ? qint64(o.value("population").toDouble()) : -1;
        p.area = o.value("area").isDouble() ? o.value("area").toDouble() : -1;
        for (const auto &c : o.value("currencies").toArray()) {
            const QJsonObject co = c.toObject();
            p.currencies.append({co.value("code").toString(), co.value("name").toString(), co.value("symbol").toString()});
        }
        p.borders = strings(o.value("borders"));
        p.unMember = o.value("unMember").toBool();
        p.independent = o.value("independent").toBool();
        p.quiz = o.value("quiz").toBool();
        p.colour = o.value("colour").toInt();
        const QJsonArray label = o.value("label").toArray();
        p.label = QPointF(label.at(0).toDouble(), label.at(1).toDouble());
        const QJsonArray bbox = o.value("bbox").toArray();
        if (bbox.size() == 4)
            p.bbox = QRectF(QPointF(bbox[0].toDouble(), bbox[1].toDouble()), QPointF(bbox[2].toDouble(), bbox[3].toDouble()));
        p.size = o.value("size").toDouble();
        p.fact = o.value("fact").toString();
        m_index.insert(p.id, m_places.size());
        m_places.append(p);
    }

    QFile meshFile(meshPath);
    if (!meshFile.open(QIODevice::ReadOnly))
        return fail(QStringLiteral("Can't open %1").arg(meshPath));
    const QByteArray bytes = meshFile.readAll();
    Reader r(bytes);
    if (!r.magic("WOWG") || r.u32() != 1)
        return fail(QStringLiteral("%1 is not a map file this version can read").arg(meshPath));
    if (r.u32() != quint32(m_places.size()))
        return fail(QStringLiteral("%1 and %2 are from different data builds").arg(placesPath, meshPath));

    const quint32 vertices = r.u32();
    meshLonLat = r.array<float>(qsizetype(vertices) * 2);
    meshCellLon = r.array<float>(vertices);
    meshPlace = r.array<quint16>(vertices);
    r.align4();
    const quint32 tris = r.u32();
    waterTriangles = int(r.u32());
    triangles = r.array<quint32>(qsizetype(tris) * 3);
    const quint32 lineVertices = r.u32();
    lineLonLat = r.array<float>(qsizetype(lineVertices) * 2);
    const quint32 segs = r.u32();
    waterSegmentStart = int(r.u32());
    segments = r.array<quint32>(qsizetype(segs) * 2);

    m_rings.clear();
    m_rings.resize(m_places.size());
    for (int i = 0; i < m_places.size() && r.ok(); ++i) {
        const quint32 polys = r.u32();
        for (quint32 p = 0; p < polys && r.ok(); ++p) {
            QVector<QVector<float>> poly;
            const quint32 rings = r.u32();
            for (quint32 k = 0; k < rings && r.ok(); ++k)
                poly.append(r.array<float>(qsizetype(r.u32()) * 2));
            m_rings[i].append(poly);
        }
    }
    if (!r.ok())
        return fail(QStringLiteral("%1 is truncated").arg(meshPath));
    for (quint32 i : std::as_const(triangles))
        if (i >= vertices)
            return fail(QStringLiteral("%1 has a triangle outside its vertices").arg(meshPath));
    for (quint32 i : std::as_const(segments))
        if (i >= lineVertices)
            return fail(QStringLiteral("%1 has a border outside its vertices").arg(meshPath));
    for (quint16 p : std::as_const(meshPlace))
        if (p >= m_places.size())
            return fail(QStringLiteral("%1 names a place that doesn't exist").arg(meshPath));
    return true;
}

QString GeoData::name(int index) const {
    if (index < 0 || index >= m_places.size())
        return {};
    const Place &p = m_places.at(index);
    return m_names.value(p.id, p.name);
}

void GeoData::setLanguage(const QString &code, const QString &catalogDirectory) {
    // English underneath, then the base language, then the regional one.
    m_names.clear();
    QStringList codes{code.section('-', 0, 0), code};
    codes.removeDuplicates();
    for (const auto &c : codes) {
        QFile file(catalogDirectory + "/" + c + ".json");
        if (!file.open(QIODevice::ReadOnly))
            continue;
        const QJsonObject o = QJsonDocument::fromJson(file.readAll()).object();
        for (auto it = o.begin(); it != o.end(); ++it)
            if (!it.value().toString().isEmpty())
                m_names.insert(it.key(), it.value().toString());
    }
}

bool GeoData::inRing(const QVector<float> &ring, double lon, double lat) {
    bool inside = false;
    const qsizetype n = ring.size() / 2;
    for (qsizetype i = 0, j = n - 1; i < n; j = i++) {
        const double xi = ring[i * 2], yi = ring[i * 2 + 1], xj = ring[j * 2], yj = ring[j * 2 + 1];
        if ((yi > lat) != (yj > lat) && lon < (xj - xi) * (lat - yi) / (yj - yi) + xi)
            inside = !inside;
    }
    return inside;
}

bool GeoData::inPlace(int index, double lon, double lat) const {
    for (const auto &poly : m_rings.at(index)) {
        if (poly.isEmpty() || !inRing(poly.first(), lon, lat))
            continue;
        bool inHole = false;
        for (qsizetype k = 1; k < poly.size() && !inHole; ++k)
            inHole = inRing(poly.at(k), lon, lat);
        if (!inHole)
            return true;
    }
    return false;
}

int GeoData::hit(double lon, double lat, bool water) const {
    // Smallest match wins, so a country enclosed by another (Lesotho, San
    // Marino) is found inside its neighbour's outline.
    int best = -1;
    double bestSize = 0;
    for (int i = 1; i < m_places.size(); ++i) {
        const Place &p = m_places.at(i);
        if (p.isWater() != water || p.bbox.isNull())
            continue;
        if (lon < p.bbox.left() || lon > p.bbox.right() || lat < p.bbox.top() || lat > p.bbox.bottom())
            continue;
        if (inPlace(i, lon, lat) && (best < 0 || p.size < bestSize)) {
            best = i;
            bestSize = p.size;
        }
    }
    return best;
}

QVector<int> GeoData::regionPlaces(const QString &region, bool quizOnly) const {
    QVector<int> out;
    for (int i = 0; i < m_places.size(); ++i) {
        const Place &p = m_places.at(i);
        if (p.inRegion(region) && (!quizOnly || p.quiz))
            out.append(i);
    }
    return out;
}
