#include "mapitem.h"

#include <QCursor>
#include <QQuickWindow>
#include <QImage>
#include <QSGFlatColorMaterial>
#include <QSGOpaqueTextureMaterial>
#include <QSGTexture>
#include <QSGGeometryNode>
#include <QSGTextNode>
#include <QSGVertexColorMaterial>
#include <QTextLayout>
#include <algorithm>
#include <cmath>

#include "geodata.h"

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kRad = kPi / 180.0;
const GeoData *s_geo = nullptr;

// Where each region is framed on the flat map, and where the globe turns to
// show it. Every flat view is the same endless Miller rectangle, like a wall
// map: the world fills the view edge to edge, a continent is that rectangle
// zoomed to it, and all of them scroll sideways without end. Oceania starts
// centred on 170°E so the Pacific islands are together.
struct Frame {
    const char *key;
    Projection::Kind kind;
    double lambda;
    double west, south, east, north;
    double globeLon, globeLat, globeZoom;
};
const Frame kFrames[] = {
    {"world", Projection::Miller, 0, -180, -58, 180, 84, 10, 20, 1.0},
    {"africa", Projection::Miller, 0, -26, -36, 60, 38, 18, 2, 1.55},
    {"asia", Projection::Miller, 0, 25, -11, 148, 60, 95, 30, 1.35},
    {"europe", Projection::Miller, 0, -25, 34, 45, 71, 15, 52, 2.3},
    {"north-america", Projection::Miller, 0, -168, 6, -12, 78, -95, 42, 1.4},
    {"south-america", Projection::Miller, 0, -84, -56, -32, 14, -60, -18, 1.6},
    {"oceania", Projection::Miller, -170, 110, -48, 230, 20, 160, -15, 1.3},
    {"water", Projection::Miller, 0, -180, -78, 180, 85, -20, 5, 1.0},
};

const Frame &frameFor(const QString &region) {
    for (const auto &f : kFrames)
        if (region == QLatin1String(f.key))
            return f;
    return kFrames[0];
}

QRgb premultiplied(const QColor &c) {
    return qPremultiply(c.rgba());
}

QColor blend(const QColor &a, const QColor &b, double t) {
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t, a.greenF() + (b.greenF() - a.greenF()) * t,
                            a.blueF() + (b.blueF() - a.blueF()) * t, 1);
}

double ease(double t) {
    return 1 - std::pow(1 - t, 3);
}

bool sameKind(const Projection &a, const Projection &b) {
    if (a.kind != b.kind)
        return false;
    return a.isGlobe() || a.lambda == b.lambda;
}

// Every geometry here is indexed. Qt draws a geometry that has vertices but
// no indices as a plain list, so a layer with nothing to show is given no
// vertices either (see the allocate calls in updatePaintNode).
QSGGeometryNode *makeNode(bool coloured, QSGGeometry::DrawingMode mode) {
    auto *geometry = new QSGGeometry(coloured ? QSGGeometry::defaultAttributes_ColoredPoint2D()
                                              : QSGGeometry::defaultAttributes_Point2D(),
                                     0, 0, QSGGeometry::UnsignedIntType);
    geometry->setDrawingMode(mode);
    geometry->setVertexDataPattern(QSGGeometry::StreamPattern);
    geometry->setIndexDataPattern(QSGGeometry::StreamPattern);
    if (mode == QSGGeometry::DrawLines)
        geometry->setLineWidth(1);
    auto *node = new QSGGeometryNode;
    node->setGeometry(geometry);
    node->setFlag(QSGNode::OwnsGeometry);
    if (coloured)
        node->setMaterial(new QSGVertexColorMaterial);
    else
        node->setMaterial(new QSGFlatColorMaterial);
    node->setFlag(QSGNode::OwnsMaterial);
    return node;
}

// The satellite image draped over the ocean sphere. The node owns its
// texture, so it is freed on the render thread with the node.
class ImageNode : public QSGGeometryNode {
public:
    ImageNode() {
        auto *g = new QSGGeometry(QSGGeometry::defaultAttributes_TexturedPoint2D(), 0, 0, QSGGeometry::UnsignedIntType);
        g->setDrawingMode(QSGGeometry::DrawTriangles);
        setGeometry(g);
        setFlag(OwnsGeometry);
        setMaterial(&m_material);
        m_material.setFiltering(QSGTexture::Linear);
        m_material.setMipmapFiltering(QSGTexture::None);
        m_material.setHorizontalWrapMode(QSGTexture::ClampToEdge);
        m_material.setVerticalWrapMode(QSGTexture::ClampToEdge);
    }
    ~ImageNode() override { delete m_texture; }
    bool hasTexture() const { return m_texture; }
    void setTexture(QSGTexture *t) {
        delete m_texture;
        m_texture = t;
        m_material.setTexture(t);
        markDirty(DirtyMaterial);
    }

private:
    QSGOpaqueTextureMaterial m_material;
    QSGTexture *m_texture = nullptr;
};

void setFlatColour(QSGGeometryNode *node, const QColor &c) {
    auto *m = static_cast<QSGFlatColorMaterial *>(node->material());
    if (m->color() != c) {
        m->setColor(c);
        node->markDirty(QSGNode::DirtyMaterial);
    }
}

} // namespace

void MapItem::Vertices::build(const float *lonLat, const float *cellLon, int n) {
    count = n;
    lam.resize(n);
    cell.resize(n);
    eex.resize(n);
    eey.resize(n);
    mercY.resize(n);
    tu.resize(n);
    tv.resize(n);
    millY.resize(n);
    ux.resize(n);
    uy.resize(n);
    uz.resize(n);
    for (int i = 0; i < n; ++i) {
        const double l = lonLat[i * 2] * kRad, p = lonLat[i * 2 + 1] * kRad;
        lam[i] = float(l);
        cell[i] = float(cellLon ? cellLon[i] * kRad : l);
        eex[i] = float(Projection::equalEarthX(p));
        eey[i] = float(Projection::equalEarthY(p));
        mercY[i] = float(Projection::mercatorY(p));
        millY[i] = float(Projection::millerY(p));
        tu[i] = (lonLat[i * 2] + 180.0f) / 360.0f;
        tv[i] = (90.0f - lonLat[i * 2 + 1]) / 180.0f;
        ux[i] = float(std::cos(p) * std::cos(l));
        uy[i] = float(std::cos(p) * std::sin(l));
        uz[i] = float(std::sin(p));
    }
}

const MapItem::Shared *MapItem::shared(const GeoData *geo) {
    static std::unique_ptr<Shared> s;
    if (s)
        return s.get();
    s = std::make_unique<Shared>();
    s->fill.build(geo->meshLonLat.constData(), geo->meshCellLon.constData(), geo->meshPlace.size());
    s->lines.build(geo->lineLonLat.constData(), nullptr, geo->lineLonLat.size() / 2);

    // The ocean is a sphere of 2° cells projected like the land, so it is a
    // rectangle on the flat maps, an oval on Equal Earth and a disc on the
    // globe, and morphs between them with everything else. It is also what
    // the satellite image is draped on, so the cells are small enough for
    // the image to line up with the borders.
    {
        QVector<float> lonLat, cells;
        for (int lon = -180; lon < 180; lon += 2) {
            for (int lat = -90; lat < 90; lat += 2) {
                const int base = lonLat.size() / 2;
                const float pts[8] = {float(lon), float(lat), float(lon + 2), float(lat),
                                      float(lon + 2), float(lat + 2), float(lon), float(lat + 2)};
                for (int k = 0; k < 4; ++k) {
                    lonLat << pts[k * 2] << pts[k * 2 + 1];
                    cells << float(lon + 1);
                }
                s->oceanTriangles << base << base + 1 << base + 2 << base << base + 2 << base + 3;
            }
        }
        s->ocean.build(lonLat.constData(), cells.constData(), lonLat.size() / 2);
    }
    // Graticule every 30°.
    {
        QVector<float> lonLat;
        auto line = [&](const QVector<QPointF> &pts) {
            for (int i = 0; i < pts.size(); ++i) {
                const int index = lonLat.size() / 2;
                lonLat << float(pts[i].x()) << float(pts[i].y());
                if (i > 0)
                    s->gridSegments << index - 1 << index;
            }
        };
        for (int lon = -180; lon <= 180; lon += 30) {
            QVector<QPointF> pts;
            for (int lat = -80; lat <= 80; lat += 2)
                pts << QPointF(lon, lat);
            line(pts);
        }
        for (int lat = -60; lat <= 60; lat += 30) {
            QVector<QPointF> pts;
            for (int lon = -180; lon <= 180; lon += 2)
                pts << QPointF(lon, lat);
            line(pts);
        }
        s->grid.build(lonLat.constData(), nullptr, lonLat.size() / 2);
    }
    return s.get();
}

void MapItem::setGeoData(const GeoData *geo) {
    s_geo = geo;
}

MapItem::MapItem(QQuickItem *parent) : QQuickItem(parent), m_geo(s_geo) {
    setFlag(ItemHasContents);
    setAcceptedMouseButtons(Qt::LeftButton);
    setAcceptHoverEvents(true);
    setClip(true);

    m_palette = {QColor("#3f5277"), QColor("#4c6040"), QColor("#6a5a3f"), QColor("#58496f"), QColor("#3b5c66"), QColor("#6a4048")};
    m_ocean = QColor("#16161e");
    m_dim = QColor("#22242f");
    m_border = m_ocean;
    m_graticule = QColor("#24283b");
    m_rim = QColor("#3b4261");
    m_labelColor = QColor("#c0caf5");
    m_accent = QColor("#7aa2f7");
    m_right = QColor("#5bbf6a");
    m_wrong = QColor("#e5534b");

    if (m_geo) {
        m_shared = shared(m_geo);
        m_scope.fill(false, m_geo->count());
        m_found.fill(false, m_geo->count());
        m_placeColour.fill(0, m_geo->count());
    }

    m_transition.setStartValue(0.0);
    m_transition.setEndValue(1.0);
    connect(&m_transition, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_t = ease(v.toDouble());
        markDirty(true);
    });
    connect(&m_transition, &QVariantAnimation::finished, this, [this] {
        m_t = 1;
        m_from = m_to;
        markDirty(true);
        m_labelsDirty = true;
        refreshMoving();
    });

    m_pulse.setStartValue(0.0);
    m_pulse.setEndValue(1.0);
    m_pulse.setDuration(1100);
    m_pulse.setLoopCount(-1);
    connect(&m_pulse, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_pulseValue = 0.5 - 0.5 * std::cos(v.toDouble() * 2 * kPi);
        markDirty(false, true);
    });

    m_wrongTimer.setSingleShot(true);
    m_wrongTimer.setInterval(750);
    connect(&m_wrongTimer, &QTimer::timeout, this, [this] {
        m_wrongFlash = -1;
        markDirty(false, true);
    });

    // A flick keeps the map moving and slows it down.
    m_inertia.setInterval(16);
    connect(&m_inertia, &QTimer::timeout, this, [this] {
        m_velocity *= 0.9;
        if (std::hypot(m_velocity.x(), m_velocity.y()) < 0.3) {
            m_inertia.stop();
            refreshMoving();
            return;
        }
        nudge(m_velocity.x(), m_velocity.y());
    });

    m_from = m_to = fittedCamera(false, m_region);
}

MapItem::~MapItem() = default;

// --- Properties ----------------------------------------------------------------

void MapItem::setView(const QString &view) {
    const bool globe = view == QLatin1String("globe");
    if (globe == m_globe)
        return;
    Camera target = fittedCamera(globe, m_region);
    if (globe && m_t >= 1 && !m_to.base.isGlobe()) {
        // Turn the globe to whatever the map was looking at.
        double lon = 0, lat = 0;
        if (resolve(m_to).inverse(anchor(m_to), &lon, &lat)) {
            target.base.lambda = -lon;
            target.base.phi = -std::clamp(lat, -60.0, 60.0);
        }
    } else if (!globe && m_t >= 1 && m_to.base.isGlobe() && target.base.kind == Projection::Miller) {
        // And unroll the map with the globe's longitude in the middle.
        View v = millerView(target);
        v.lon = std::remainder(-m_to.base.lambda * kRad, 2 * kPi);
        target = fromMillerView(target, v);
    }
    m_globe = globe;
    animateTo(target, 650);
    emit viewChanged();
}

void MapItem::setRegion(const QString &region) {
    if (region == m_region)
        return;
    m_region = region;
    if (m_scopeIds.isEmpty() && m_geo)
        for (int i = 0; i < m_geo->count(); ++i)
            m_scope[i] = false;
    animateTo(fittedCamera(m_globe, m_region));
    m_labelsDirty = true;
    markDirty(true, true);
    emit regionChanged();
}

void MapItem::setLabels(bool on) {
    if (on == m_labels)
        return;
    m_labels = on;
    m_labelsDirty = true;
    update();
    emit labelsChanged();
}

void MapItem::setQuizMode(bool on) {
    if (on == m_quizMode)
        return;
    m_quizMode = on;
    m_hovered = -1;
    emit hoveredIdChanged();
    markDirty(true, true);
    emit quizModeChanged();
}

void MapItem::setScopeIds(const QStringList &ids) {
    if (ids == m_scopeIds)
        return;
    m_scopeIds = ids;
    if (m_geo) {
        m_scope.fill(false, m_geo->count());
        for (const auto &id : ids)
            if (const int i = m_geo->indexOf(id); i >= 0)
                m_scope[i] = true;
    }
    markDirty(true, true);
    emit scopeIdsChanged();
}

void MapItem::setFoundIds(const QStringList &ids) {
    if (ids == m_foundIds)
        return;
    m_foundIds = ids;
    if (m_geo) {
        m_found.fill(false, m_geo->count());
        for (const auto &id : ids)
            if (const int i = m_geo->indexOf(id); i >= 0)
                m_found[i] = true;
    }
    markDirty(false, true);
    emit foundIdsChanged();
}

void MapItem::setSelectedId(const QString &id) {
    if (id == m_selectedId)
        return;
    m_selectedId = id;
    m_selected = m_geo ? m_geo->indexOf(id) : -1;
    markDirty(false, true);
    emit selectedIdChanged();
}

void MapItem::setRevealId(const QString &id) {
    if (id == m_revealId)
        return;
    m_revealId = id;
    m_reveal = m_geo ? m_geo->indexOf(id) : -1;
    if (m_reveal >= 0)
        m_pulse.start();
    else
        m_pulse.stop();
    markDirty(false, true);
    emit revealIdChanged();
}

QString MapItem::hoveredId() const {
    return m_geo && m_hovered > 0 ? m_geo->place(m_hovered).id : QString();
}

void MapItem::setMapStyle(const QString &style) {
    const bool satellite = style == QLatin1String("satellite");
    if (style == mapStyle())
        return;
    m_satellite = satellite;
    m_mapStyle = satellite ? QStringLiteral("satellite") : style;
    m_styleDirty = true;
    m_labelsDirty = true;
    markDirty(true, true);
    emit mapStyleChanged();
}

void MapItem::setLabelOutlineColor(const QColor &c) {
    if (c == m_labelOutline)
        return;
    m_labelOutline = c;
    m_labelsDirty = true;
    update();
    emit styleChanged();
}

void MapItem::setNamesRevision(int revision) {
    if (revision == m_namesRevision)
        return;
    m_namesRevision = revision;
    m_labelsDirty = true;
    update();
    emit namesRevisionChanged();
}

void MapItem::setLeftInset(qreal v) { if (v != m_leftInset) { m_leftInset = v; animateTo(fittedCamera(m_globe, m_region)); emit insetsChanged(); } }
void MapItem::setRightInset(qreal v) { if (v != m_rightInset) { m_rightInset = v; animateTo(fittedCamera(m_globe, m_region)); emit insetsChanged(); } }
void MapItem::setTopInset(qreal v) { if (v != m_topInset) { m_topInset = v; animateTo(fittedCamera(m_globe, m_region)); emit insetsChanged(); } }
void MapItem::setBottomInset(qreal v) { if (v != m_bottomInset) { m_bottomInset = v; animateTo(fittedCamera(m_globe, m_region)); emit insetsChanged(); } }

QVariantList MapItem::fillPalette() const {
    QVariantList out;
    for (const auto &c : m_palette)
        out << c;
    return out;
}

void MapItem::setFillPalette(const QVariantList &colors) {
    QList<QColor> list;
    for (const auto &v : colors)
        list << v.value<QColor>();
    if (list.isEmpty() || list == m_palette)
        return;
    m_palette = list;
    m_styleDirty = true;
    markDirty(false, true);
    emit styleChanged();
}

#define MAP_COLOUR_SETTER(name, member, labels)                \
    void MapItem::name(const QColor &c) {                      \
        if (c == member)                                       \
            return;                                            \
        member = c;                                            \
        m_styleDirty = true;                                   \
        if (labels)                                            \
            m_labelsDirty = true;                              \
        markDirty(false, true);                                \
        emit styleChanged();                                   \
    }
MAP_COLOUR_SETTER(setOceanColor, m_ocean, false)
MAP_COLOUR_SETTER(setDimColor, m_dim, false)
MAP_COLOUR_SETTER(setBorderColor, m_border, false)
MAP_COLOUR_SETTER(setGraticuleColor, m_graticule, false)
MAP_COLOUR_SETTER(setRimColor, m_rim, false)
MAP_COLOUR_SETTER(setLabelColor, m_labelColor, true)
MAP_COLOUR_SETTER(setAccentColor, m_accent, false)
MAP_COLOUR_SETTER(setRightColor, m_right, false)
MAP_COLOUR_SETTER(setWrongColor, m_wrong, false)
#undef MAP_COLOUR_SETTER

void MapItem::setLabelFont(const QFont &f) {
    if (f == m_labelFont)
        return;
    m_labelFont = f;
    m_labelsDirty = true;
    update();
    emit styleChanged();
}

// --- Camera --------------------------------------------------------------------

QRectF MapItem::contentRect() const {
    const QRectF r = boundingRect().adjusted(m_leftInset, m_topInset, -m_rightInset, -m_bottomInset);
    if (r.width() < 50 || r.height() < 50)
        return boundingRect();
    return r.adjusted(12, 12, -12, -12);
}

MapItem::Camera MapItem::fittedCamera(bool globe, const QString &region) const {
    const Frame &f = frameFor(region);
    const QRectF rect = contentRect();
    Camera c;
    if (globe) {
        c.base.kind = Projection::Orthographic;
        c.base.lambda = -f.globeLon;
        c.base.phi = -f.globeLat;
        c.base.k = std::max(10.0, std::min(rect.width(), rect.height()) / 2 - 8);
        c.base.tx = rect.center().x();
        c.base.ty = rect.center().y();
        c.zoom = f.globeZoom;
    } else if (f.kind == Projection::Miller && f.east - f.west < 360) {
        // A continent: its box fits the space beside the panels.
        c.base.kind = Projection::Miller;
        c.base.lambda = f.lambda;
        c.base.phi = 0;
        c.base.fit(rect, Projection::boxOutline(f.west, f.south, f.east, f.north));
    } else if (f.kind == Projection::Miller) {
        // The world, edge to edge: the frame's latitudes fill the height or
        // 356° of longitude fill the width, whichever is bigger, and the rest
        // is cropped. Slightly under 360° keeps the edges covered while the
        // map scrolls round.
        const QRectF full = boundingRect();
        const double yS = Projection::millerY(f.south * kRad), yN = Projection::millerY(f.north * kRad);
        c.base.kind = Projection::Miller;
        c.base.lambda = f.lambda;
        c.base.phi = 0;
        c.base.k = std::max(full.width() / (2 * kPi * 356 / 360), full.height() / (yN - yS));
        c.base.tx = full.center().x() - c.base.k * f.globeLon * kRad;
        c.base.ty = full.center().y() + c.base.k * (yN + yS) / 2;
    } else {
        c.base.kind = f.kind;
        c.base.lambda = f.lambda;
        c.base.phi = 0;
        c.base.fit(rect, Projection::boxOutline(f.west, f.south, f.east, f.north));
    }
    return c;
}

QPointF MapItem::anchor(const Camera &c) const {
    return c.base.kind == Projection::Miller ? boundingRect().center() : contentRect().center();
}

MapItem::View MapItem::millerView(const Camera &c) const {
    const QPointF a = anchor(c);
    const double k = c.base.k * c.zoom;
    const double h = c.pan.x() + c.zoom * (c.base.tx - a.x()), v = c.pan.y() + c.zoom * (c.base.ty - a.y());
    return {k, std::remainder(-h / k - c.base.lambda * kRad, 2 * kPi), v / k};
}

MapItem::Camera MapItem::fromMillerView(const Camera &like, const View &v) const {
    Camera c = like;
    c.zoom = v.k / c.base.k;
    const QPointF a = anchor(c);
    const double k = v.k;
    const double x = std::remainder(v.lon + c.base.lambda * kRad, 2 * kPi);
    c.pan = QPointF(-x * k - c.zoom * (c.base.tx - a.x()), v.y * k - c.zoom * (c.base.ty - a.y()));
    return c;
}

// The oval world the rectangle folds into on its way to the globe: Equal
// Earth across the full width, with the same seam as the rectangle so no
// piece of the map changes side, and the same longitude in the middle.
Projection MapItem::waypoint(const Projection &miller) const {
    Projection w;
    w.kind = Projection::EqualEarth;
    w.lambda = miller.lambda;
    w.fit(boundingRect().adjusted(8, 8, -8, -8), Projection::boxOutline(-180, -58, 180, 84));
    const QPointF centre = boundingRect().center();
    double lon = 0, lat = 0;
    if (miller.inverse(centre, &lon, &lat)) {
        QPointF s;
        w.forward(lon, 0, &s);
        w.tx += centre.x() - s.x();
    }
    return w;
}

Projection MapItem::resolve(const Camera &c) const {
    Projection p = c.base;
    p.k *= c.zoom;
    if (p.kind == Projection::Miller) {
        // Sideways scrolling turns the world in whole 2° steps, so the seam
        // always falls between the 2° cells the map is cut into, and the
        // rest of the offset is a plain shift.
        const QPointF a = anchor(c);
        const double h = c.pan.x() + c.zoom * (c.base.tx - a.x());
        const double step = 2 * kRad;
        const double n = std::round(h / p.k / step);
        p.lambda = std::remainder(c.base.lambda + n * 2, 360.0);
        p.tx = a.x() + h - n * step * p.k;
        p.ty = a.y() + c.pan.y() + c.zoom * (c.base.ty - a.y());
    } else if (!p.isGlobe()) {
        const QPointF centre = contentRect().center();
        p.tx = centre.x() + c.pan.x() + c.zoom * (c.base.tx - centre.x());
        p.ty = centre.y() + c.pan.y() + c.zoom * (c.base.ty - centre.y());
    }
    return p;
}

// Keeps the middle of the view over the world, so the map can't be lost
// off-screen.
void MapItem::clampFlat(Camera &c) const {
    if (c.base.isGlobe())
        return;
    if (c.base.kind == Projection::Miller) {
        // Endless sideways; up and down only as far as the poles. A region
        // can be zoomed out until the whole world spans the view, never so
        // far that the sides show.
        View v = millerView(c);
        const double fillWorld = boundingRect().width() / (2 * kPi * 356 / 360);
        v.k = std::clamp(v.k, std::min(c.base.k, fillWorld), c.base.k * 40);
        const double half = boundingRect().height() / 2 / v.k;
        const double top = Projection::millerY(kPi / 2);
        v.y = half >= top ? 0 : std::clamp(v.y, -top + half, top - half);
        c = fromMillerView(c, v);
        return;
    }
    c.zoom = std::clamp(c.zoom, 0.8, 40.0);
    const Projection p = resolve(c);
    const QPointF centre = contentRect().center();
    const double maxX = c.base.kind == Projection::EqualEarth ? kPi * Projection::equalEarthX(0) : kPi;
    const double maxY = c.base.kind == Projection::EqualEarth ? Projection::equalEarthY(kPi / 2)
                                                              : Projection::mercatorY(Projection::kMaxMercatorLat * kRad);
    const double rawX = (centre.x() - p.tx) / p.k, rawY = (p.ty - centre.y()) / p.k;
    const double cx = std::clamp(rawX, -maxX, maxX), cy = std::clamp(rawY, -maxY, maxY);
    c.pan += QPointF((rawX - cx) * p.k, -(rawY - cy) * p.k);
}

void MapItem::animateTo(const Camera &target, int duration) {
    // Calls that land in the same moment (a quiz start sets region, insets
    // and mode together) retarget one animation instead of restarting it.
    const bool justStarted = m_transition.state() == QAbstractAnimation::Running && m_t < 0.05;
    if (!justStarted)
        finishTransition();
    m_to = target;
    if (width() <= 0 || height() <= 0) {
        m_from = m_to;
        m_t = 1;
        markDirty(true);
        return;
    }
    m_transition.stop();
    m_transition.setDuration(duration);
    m_t = 0;
    m_transition.start();
    m_labelsDirty = true;
    setMoving(true);
    markDirty(true);
}

void MapItem::finishTransition() {
    if (m_transition.state() == QAbstractAnimation::Running)
        m_transition.stop();
    m_t = 1;
    m_from = m_to;
}

void MapItem::zoomBy(qreal factor) {
    Camera c = m_to;
    finishTransition();
    if (c.base.isGlobe()) {
        c.zoom = std::clamp(c.zoom * factor, 0.7, 14.0);
    } else {
        c.pan *= factor;
        c.zoom *= factor;
        clampFlat(c);
    }
    animateTo(c, 220);
}

void MapItem::resetView() {
    animateTo(fittedCamera(m_globe, m_region));
}

void MapItem::nudge(qreal dx, qreal dy) {
    finishTransition();
    if (m_to.base.isGlobe()) {
        const double k = resolve(m_to).k;
        m_to.base.lambda += dx / k / kRad;
        m_to.base.phi = std::clamp(m_to.base.phi - dy / k / kRad, -80.0, 80.0);
        while (m_to.base.lambda > 180) m_to.base.lambda -= 360;
        while (m_to.base.lambda < -180) m_to.base.lambda += 360;
    } else {
        m_to.pan += QPointF(dx, dy);
        clampFlat(m_to);
    }
    m_from = m_to;
    markDirty(true);
}

void MapItem::focusPlace(const QString &id) {
    if (!m_geo)
        return;
    const int index = m_geo->indexOf(id);
    if (index < 0)
        return;
    const Place &p = m_geo->place(index);
    Camera c = fittedCamera(m_globe, m_region);
    const double spanLon = p.bbox.width() > 300 ? 30 : std::max(1.0, p.bbox.width());
    const double spanLat = std::max(1.0, p.bbox.height());
    if (c.base.kind == Projection::Miller) {
        const QRectF full = boundingRect();
        const double lat = p.label.y() * kRad;
        const double w = spanLon * kRad;
        const double h = Projection::millerY(std::min(1.5, lat + spanLat * kRad / 2))
                       - Projection::millerY(std::max(-1.5, lat - spanLat * kRad / 2));
        View v;
        v.k = std::clamp(std::min(full.width() * 0.4 / w, full.height() * 0.4 / h), c.base.k, c.base.k * 12);
        v.lon = p.label.x() * kRad + (m_focusRightInset / 2) / v.k;
        v.y = Projection::millerY(lat);
        c = fromMillerView(c, v);
        clampFlat(c);
    } else if (c.base.isGlobe()) {
        c.base.lambda = -p.label.x();
        c.base.phi = -std::clamp(p.label.y(), -70.0, 70.0);
        const double span = std::max(spanLon * std::cos(p.label.y() * kRad), spanLat);
        c.zoom = std::clamp(70.0 / span, 1.0, 8.0);
    } else {
        const QRectF rect = contentRect();
        QPointF a, b, centre;
        c.base.forward(p.label.x(), p.label.y(), &centre);
        c.base.forward(p.label.x() - spanLon / 2, p.label.y() - spanLat / 2, &a);
        c.base.forward(p.label.x() + spanLon / 2, p.label.y() + spanLat / 2, &b);
        const double w = std::max(4.0, std::abs(b.x() - a.x())), h = std::max(4.0, std::abs(b.y() - a.y()));
        c.zoom = std::clamp(std::min(rect.width() * 0.4 / w, rect.height() * 0.4 / h), 1.0, 12.0);
        const QPointF target = rect.center() - QPointF(m_focusRightInset / 2, 0);
        c.pan = -(centre - target) * c.zoom;
        clampFlat(c);
    }
    animateTo(c, 600);
}

// --- Interaction ---------------------------------------------------------------

void MapItem::setMoving(bool moving) {
    if (moving == m_moving)
        return;
    m_moving = moving;
    emit movingChanged();
}

void MapItem::refreshMoving() {
    setMoving(m_dragging || m_inertia.isActive() || m_transition.state() == QAbstractAnimation::Running);
}

void MapItem::markDirty(bool positions, bool colours) {
    if (positions)
        m_positionsDirty = true;
    if (colours)
        m_coloursDirty = true;
    update();
}

void MapItem::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) {
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.size() == oldGeometry.size())
        return;
    // Keep the user's zoom and pan, and the globe's turn, across a resize.
    auto refit = [this](Camera c) {
        Camera fresh = fittedCamera(c.base.isGlobe(), m_region);
        if (c.base.isGlobe()) {
            fresh.base.lambda = c.base.lambda;
            fresh.base.phi = c.base.phi;
        } else {
            fresh.pan = c.pan;
        }
        fresh.zoom = c.zoom;
        return fresh;
    };
    finishTransition();
    if (oldGeometry.isEmpty())
        m_to = fittedCamera(m_globe, m_region);
    else
        m_to = refit(m_to);
    m_from = m_to;
    m_labelsDirty = true;
    markDirty(true);
}

int MapItem::placeIndexAt(const QPointF &pos) const {
    if (!m_geo || m_mixed || m_t < 1)
        return -1;
    // Dots for places too small to hit come first.
    int best = -1;
    double bestDistance = 9;
    for (int i : m_tiny) {
        QPointF s;
        if (!m_current.forward(m_geo->place(i).label.x(), m_geo->place(i).label.y(), &s))
            continue;
        const double d = std::hypot(s.x() - pos.x(), s.y() - pos.y());
        if (d < bestDistance) {
            bestDistance = d;
            best = i;
        }
    }
    if (best >= 0)
        return best;
    double lon = 0, lat = 0;
    if (!m_current.inverse(pos, &lon, &lat))
        return -1;
    return m_geo->hit(lon, lat, m_region == QLatin1String("water"));
}

QString MapItem::placeAt(qreal x, qreal y) const {
    const int i = placeIndexAt(QPointF(x, y));
    return i > 0 ? m_geo->place(i).id : QString();
}

QPointF MapItem::placePoint(const QString &id) const {
    const int i = m_geo ? m_geo->indexOf(id) : -1;
    QPointF s(-1, -1);
    if (i >= 0)
        resolve(m_to).forward(m_geo->place(i).label.x(), m_geo->place(i).label.y(), &s);
    return s;
}

void MapItem::holdTransition(qreal progress) {
    if (m_transition.state() == QAbstractAnimation::Running)
        m_transition.pause();
    m_t = ease(std::clamp(progress, 0.0, 1.0));
    markDirty(true);
}

void MapItem::mousePressEvent(QMouseEvent *event) {
    // Pressing the map takes the keyboard back from a text field, so its
    // shortcuts work again.
    forceActiveFocus(Qt::MouseFocusReason);
    m_pressed = true;
    m_dragging = false;
    m_pressPos = m_lastPos = event->position();
    m_velocity = {};
    m_inertia.stop();
    m_lastMove.start();
    if (m_transition.state() == QAbstractAnimation::Running) {
        finishTransition();
        markDirty(true);
    }
    event->accept();
}

void MapItem::mouseMoveEvent(QMouseEvent *event) {
    if (!m_pressed)
        return;
    const QPointF pos = event->position();
    if (!m_dragging && std::hypot(pos.x() - m_pressPos.x(), pos.y() - m_pressPos.y()) > 4) {
        m_dragging = true;
        refreshMoving();
    }
    if (m_dragging) {
        const QPointF delta = pos - m_lastPos;
        const qint64 ms = std::max<qint64>(1, m_lastMove.restart());
        m_velocity = m_velocity * 0.4 + delta * (16.0 / ms) * 0.6;
        // The surface follows the pointer, on the map and on the globe.
        nudge(delta.x(), delta.y());
    }
    m_lastPos = pos;
}

void MapItem::mouseReleaseEvent(QMouseEvent *event) {
    const bool wasDrag = m_dragging;
    m_pressed = m_dragging = false;
    if (!wasDrag) {
        const int i = placeIndexAt(event->position());
        if (m_quizMode) {
            if (i > 0 && active(i))
                emit placeClicked(m_geo->place(i).id);
        } else {
            emit placeClicked(i > 0 ? m_geo->place(i).id : QString());
        }
    } else if (m_lastMove.elapsed() < 60 && std::hypot(m_velocity.x(), m_velocity.y()) > 2) {
        m_inertia.start();
    }
    refreshMoving();
    event->accept();
}

void MapItem::mouseDoubleClickEvent(QMouseEvent *event) {
    // Zoom in on the spot, as maps do.
    Camera c = m_to;
    finishTransition();
    if (c.base.isGlobe()) {
        c.zoom = std::clamp(c.zoom * 1.8, 0.7, 14.0);
    } else {
        const QPointF p = event->position() - anchor(c);
        c.pan = p * (1 - 1.8) + c.pan * 1.8;
        c.zoom *= 1.8;
        clampFlat(c);
    }
    animateTo(c, 260);
    event->accept();
}

void MapItem::wheelEvent(QWheelEvent *event) {
    const double steps = !event->pixelDelta().isNull() ? event->pixelDelta().y() / 40.0 : event->angleDelta().y() / 120.0;
    const double factor = std::pow(1.2, steps);
    finishTransition();
    Camera &c = m_to;
    if (c.base.isGlobe()) {
        c.zoom = std::clamp(c.zoom * factor, 0.7, 14.0);
    } else {
        const double before = c.zoom;
        // The rectangular map can zoom out until the world spans the view.
        const double least = c.base.kind == Projection::Miller
            ? std::min(1.0, boundingRect().width() / (2 * kPi * 356 / 360) / c.base.k) : 0.8;
        c.zoom = std::clamp(c.zoom * factor, least, 40.0);
        const double f = c.zoom / before;
        const QPointF p = event->position() - anchor(c);
        c.pan = p * (1 - f) + c.pan * f;
        clampFlat(c);
    }
    m_from = m_to;
    markDirty(true);
    event->accept();
}

void MapItem::hoverMoveEvent(QHoverEvent *event) {
    int i = placeIndexAt(event->position());
    if (i > 0 && m_quizMode && !active(i))
        i = -1;
    if (i == m_hovered)
        return;
    m_hovered = i;
    setCursor(i > 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
    markDirty(false, true);
    emit hoveredIdChanged();
}

void MapItem::hoverLeaveEvent(QHoverEvent *) {
    if (m_hovered < 0)
        return;
    m_hovered = -1;
    markDirty(false, true);
    emit hoveredIdChanged();
}

void MapItem::flashWrong(const QString &id) {
    m_wrongFlash = m_geo ? m_geo->indexOf(id) : -1;
    m_wrongTimer.start();
    markDirty(false, true);
}

// --- Frame ----------------------------------------------------------------------

bool MapItem::active(int index) const {
    if (!m_geo || index <= 0)
        return false;
    if (!m_scopeIds.isEmpty())
        return m_scope.at(index);
    return m_geo->place(index).inRegion(m_region);
}

QColor MapItem::fillFor(int index) const {
    const Place &p = m_geo->place(index);
    const bool water = m_region == QLatin1String("water");
    if (m_satellite) {
        // Over imagery, places are tinted rather than painted, and a place
        // with nothing to say is left clear.
        auto tint = [](QColor c, double a) { c.setAlphaF(a); return c; };
        QColor c = Qt::transparent;
        if (p.isWater())
            c = water ? tint(m_palette.at(p.colour % m_palette.size()), 0.45) : QColor(Qt::transparent);
        else if (p.kind == Place::Land || water || !active(index))
            c = tint(Qt::black, 0.5);
        if (m_found.value(index))
            c = tint(m_right, 0.62);
        if (index == m_wrongFlash)
            c = tint(m_wrong, 0.7);
        if (index == m_reveal)
            c = tint(m_accent, 0.25 + 0.45 * m_pulseValue);
        if (index == m_selected)
            c = tint(m_accent, 0.5);
        if (index == m_hovered)
            c = c.alpha() ? tint(c.lighter(130), c.alphaF()) : tint(Qt::white, 0.22);
        return c;
    }
    QColor c;
    if (p.isWater())
        c = water ? m_palette.at(p.colour % m_palette.size()) : m_ocean;
    else if (p.kind == Place::Land || water || !active(index))
        c = m_dim;
    else
        c = m_palette.at(p.colour % m_palette.size());
    if (m_found.value(index))
        c = m_right;
    if (index == m_wrongFlash)
        c = m_wrong;
    if (index == m_reveal)
        c = blend(c, m_accent, 0.3 + 0.7 * m_pulseValue);
    if (index == m_selected)
        c = m_accent;
    if (index == m_hovered)
        c = blend(c, m_labelColor, 0.2);
    return c;
}

void MapItem::updateColours() {
    if (!m_geo)
        return;
    for (int i = 0; i < m_geo->count(); ++i)
        m_placeColour[i] = premultiplied(fillFor(i));
    m_coloursDirty = false;
}

void MapItem::project(const Vertices &v, const Projection &p, QVector<float> &xy, QVector<float> &depth) const {
    const int n = v.count;
    xy.resize(n * 2);
    depth.resize(n);
    float *out = xy.data();
    float *d = depth.data();
    const float k = float(p.k), tx = float(p.tx), ty = float(p.ty);
    if (p.isGlobe()) {
        const double dl = p.lambda * kRad, dp = p.phi * kRad;
        const float cl = float(std::cos(dl)), sl = float(std::sin(dl)), cp = float(std::cos(dp)), sp = float(std::sin(dp));
        for (int i = 0; i < n; ++i) {
            const float x1 = v.ux[i] * cl - v.uy[i] * sl;
            const float y1 = v.ux[i] * sl + v.uy[i] * cl;
            const float z1 = v.uz[i];
            const float x2 = x1 * cp - z1 * sp;
            const float z2 = z1 * cp + x1 * sp;
            float X = y1, Y = z2;
            if (x2 < 0) {
                // Far side: pinned to the rim, so a triangle half round the
                // back still meets the edge of the disc.
                const float r = std::sqrt(X * X + Y * Y);
                if (r > 0) {
                    X /= r;
                    Y /= r;
                }
            }
            out[i * 2] = tx + k * X;
            out[i * 2 + 1] = ty - k * Y;
            d[i] = x2;
        }
    } else {
        const float l0 = float(p.lambda * kRad), pi = float(kPi);
        const bool ee = p.kind == Projection::EqualEarth;
        const bool miller = p.kind == Projection::Miller;
        for (int i = 0; i < n; ++i) {
            // Wrap by the vertex's cell, so every vertex of a cell lands on
            // the same side of the seam.
            const float ref = v.cell[i] + l0;
            const float lam = v.lam[i] + l0 + (ref > pi ? -2 * pi : ref < -pi ? 2 * pi : 0);
            const float x = ee ? lam * v.eex[i] : lam;
            const float y = ee ? v.eey[i] : miller ? v.millY[i] : v.mercY[i];
            out[i * 2] = tx + k * x;
            out[i * 2 + 1] = ty - k * y;
            d[i] = 1;
        }
    }
}

void MapItem::updatePositions() {
    const Projection to = resolve(m_to);
    m_mixed = false;
    m_cullBelow = -2;

    // Positions blend from projection A to projection B by u. When both ends
    // are the same kind the camera itself is interpolated instead.
    Projection a, b;
    double u = 1;
    bool cullFromA = false;
    if (m_t >= 1) {
        m_current = to;
    } else if (m_from.base.kind == Projection::Miller && m_to.base.kind == Projection::Miller) {
        // Pan and zoom the rectangular map, the short way round the world,
        // whether it is a zoom, a scroll or a move to another region.
        const View va = millerView(m_from), vb = millerView(m_to);
        View v;
        v.k = va.k * std::pow(vb.k / va.k, m_t);
        v.lon = va.lon + std::remainder(vb.lon - va.lon, 2 * kPi) * m_t;
        v.y = va.y + (vb.y - va.y) * m_t;
        m_current = resolve(fromMillerView(m_to, v));
    } else {
        const Projection from = resolve(m_from);
        if (sameKind(from, to)) {
            Projection p = to;
            const double t = m_t;
            if (to.isGlobe()) {
                double dl = to.lambda - from.lambda;
                while (dl > 180) dl -= 360;
                while (dl < -180) dl += 360;
                p.lambda = from.lambda + dl * t;
                p.phi = from.phi + (to.phi - from.phi) * t;
            }
            // Zoom moves geometrically, so a big zoom doesn't rush its start.
            p.k = from.k * std::pow(to.k / from.k, t);
            const double s = (p.k - from.k) / (to.k - from.k == 0 ? 1 : to.k - from.k);
            const double w = std::abs(to.k - from.k) < 1e-9 ? t : std::clamp(s, 0.0, 1.0);
            p.tx = from.tx + (to.tx - from.tx) * w;
            p.ty = from.ty + (to.ty - from.ty) * w;
            m_current = p;
        } else {
            m_mixed = true;
            m_current = m_t < 0.5 ? from : to;
            a = from;
            b = to;
            u = m_t;
            // The rectangular world folds into the oval first, then the oval
            // closes round into the globe; going back, the reverse.
            constexpr double fold = 0.45;
            if (from.kind == Projection::Miller && to.isGlobe()) {
                const Projection w = waypoint(from);
                if (m_t < fold) {
                    b = w;
                    u = m_t / fold;
                } else {
                    a = w;
                    u = (m_t - fold) / (1 - fold);
                }
            } else if (from.isGlobe() && to.kind == Projection::Miller) {
                const Projection w = waypoint(to);
                if (m_t < 1 - fold) {
                    b = w;
                    u = m_t / (1 - fold);
                } else {
                    a = w;
                    u = (m_t - (1 - fold)) / fold;
                }
            }
            // How far round the globe triangles are kept while it opens or
            // closes: the near hemisphere at the globe end, all of it at the
            // flat end.
            if (b.isGlobe())
                m_cullBelow = float(std::cos((180 - 90 * u) * kRad));
            else if (a.isGlobe()) {
                m_cullBelow = float(std::cos((90 + 90 * u) * kRad));
                cullFromA = true;
            }
        }
    }
    if (!m_mixed && m_current.isGlobe())
        m_cullBelow = 0;

    auto run = [&](const Vertices &v, QVector<float> &xy, QVector<float> &depth) {
        if (!m_mixed) {
            project(v, m_current, xy, depth);
            return;
        }
        project(v, a, m_fromXY, m_fromDepth);
        project(v, b, xy, depth);
        const float t = float(u);
        for (int i = 0; i < v.count * 2; ++i)
            xy[i] = m_fromXY[i] + (xy[i] - m_fromXY[i]) * t;
        // Culling reads the globe side's depth.
        if (cullFromA)
            depth = m_fromDepth;
    };
    run(m_shared->fill, m_fillXY, m_fillDepth);
    run(m_shared->lines, m_lineXY, m_lineDepth);
    run(m_shared->ocean, m_oceanXY, m_oceanDepth);
    run(m_shared->grid, m_gridXY, m_gridDepth);
    m_positionsDirty = false;
}

double MapItem::pixelsPerDegree(int index) const {
    const QPointF l = m_geo->place(index).label;
    QPointF a, b;
    m_current.forward(l.x(), l.y() - 0.5, &a);
    m_current.forward(l.x(), l.y() + 0.5, &b);
    return std::hypot(b.x() - a.x(), b.y() - a.y());
}

void MapItem::updateTinyPlaces() {
    m_tiny.clear();
    if (!m_geo || m_mixed || m_region == QLatin1String("water"))
        return;
    // In a quiz every place being asked about must be reachable. Exploring,
    // dots only appear once zoomed in from the whole world, and only for
    // countries, so the world view isn't speckled with islands.
    const bool worldView = !m_quizMode && m_region == QLatin1String("world") && m_to.zoom < 1.5 && !m_to.base.isGlobe();
    if (worldView)
        return;
    // Not under the chips or panels laid over the map.
    const QRectF visible = boundingRect().adjusted(m_leftInset, m_topInset, -m_rightInset, -m_bottomInset);
    for (int i = 1; i < m_geo->count(); ++i) {
        const Place &p = m_geo->place(i);
        if (p.kind != Place::Country || !p.quiz || (m_quizMode && !active(i)))
            continue;
        if (std::sqrt(p.size) * pixelsPerDegree(i) >= 6)
            continue;
        QPointF s;
        if (m_current.forward(p.label.x(), p.label.y(), &s) && visible.contains(s))
            m_tiny << i;
    }
}

QSGNode *MapItem::updatePaintNode(QSGNode *old, UpdatePaintNodeData *) {
    if (!m_geo)
        return old;
    QSGNode *root = old;
    if (!root) {
        root = new QSGNode;
        root->appendChildNode(new ImageNode);                               // satellite
        root->appendChildNode(makeNode(false, QSGGeometry::DrawTriangles)); // ocean
        root->appendChildNode(makeNode(false, QSGGeometry::DrawLines));     // graticule
        root->appendChildNode(makeNode(true, QSGGeometry::DrawTriangles));  // fills
        root->appendChildNode(makeNode(false, QSGGeometry::DrawLines));     // borders
        root->appendChildNode(makeNode(false, QSGGeometry::DrawLines));     // globe rim
        root->appendChildNode(makeNode(true, QSGGeometry::DrawTriangles));  // dots
        root->appendChildNode(new QSGNode);                                 // labels
        m_positionsDirty = m_coloursDirty = m_labelsDirty = m_styleDirty = true;
    }
    auto *imageNode = static_cast<ImageNode *>(root->childAtIndex(0));
    auto *oceanNode = static_cast<QSGGeometryNode *>(root->childAtIndex(1));
    auto *gridNode = static_cast<QSGGeometryNode *>(root->childAtIndex(2));
    auto *fillNode = static_cast<QSGGeometryNode *>(root->childAtIndex(3));
    auto *borderNode = static_cast<QSGGeometryNode *>(root->childAtIndex(4));
    auto *rimNode = static_cast<QSGGeometryNode *>(root->childAtIndex(5));
    auto *dotNode = static_cast<QSGGeometryNode *>(root->childAtIndex(6));
    QSGNode *labelRoot = root->childAtIndex(7);

    // The image is decoded only while satellite is showing, and both the
    // decoded copy and the texture are let go when it isn't.
    if (m_satellite && !imageNode->hasTexture() && window()) {
        const QImage earth(QStringLiteral(":/imagery/earth.jpg"));
        if (!earth.isNull())
            imageNode->setTexture(window()->createTextureFromImage(earth));
    } else if (!m_satellite && imageNode->hasTexture()) {
        imageNode->setTexture(nullptr);
        imageNode->geometry()->allocate(0, 0);
        imageNode->markDirty(QSGNode::DirtyGeometry);
    }

    const bool positions = m_positionsDirty, colours = m_coloursDirty || m_styleDirty;
    if (m_positionsDirty)
        updatePositions();
    if (m_coloursDirty)
        updateColours();
    m_styleDirty = false;

    setFlatColour(oceanNode, m_ocean);
    setFlatColour(gridNode, m_graticule);
    setFlatColour(borderNode, m_border);
    setFlatColour(rimNode, m_rim);

    const Projection to = resolve(m_to);
    const float cullBelow = m_cullBelow;
    const bool culling = cullBelow > -1.5;
    const double seam = std::max(m_current.k, to.k) * 1.0;

    if (positions) {
        // Ocean.
        QSGGeometry *g = oceanNode->geometry();
        QVector<quint32> idx;
        idx.reserve(m_shared->oceanTriangles.size());
        for (int t = 0; t < m_shared->oceanTriangles.size(); t += 3) {
            const quint32 a = m_shared->oceanTriangles[t], b = m_shared->oceanTriangles[t + 1], c = m_shared->oceanTriangles[t + 2];
            if (culling && m_oceanDepth[a] < cullBelow && m_oceanDepth[b] < cullBelow && m_oceanDepth[c] < cullBelow)
                continue;
            idx << a << b << c;
        }
        const Vertices &ocean = m_shared->ocean;
        if (m_satellite && imageNode->hasTexture()) {
            QSGGeometry *ig = imageNode->geometry();
            ig->allocate(idx.isEmpty() ? 0 : ocean.count, idx.size());
            auto *iv = ig->vertexDataAsTexturedPoint2D();
            for (int i = 0; i < ig->vertexCount(); ++i)
                iv[i].set(m_oceanXY[i * 2], m_oceanXY[i * 2 + 1], ocean.tu[i], ocean.tv[i]);
            std::copy(idx.cbegin(), idx.cend(), ig->indexDataAsUInt());
            imageNode->markDirty(QSGNode::DirtyGeometry);
            idx.clear();
        }
        g->allocate(idx.isEmpty() ? 0 : ocean.count, idx.size());
        auto *v = g->vertexDataAsPoint2D();
        for (int i = 0; i < g->vertexCount(); ++i)
            v[i].set(m_oceanXY[i * 2], m_oceanXY[i * 2 + 1]);
        std::copy(idx.cbegin(), idx.cend(), g->indexDataAsUInt());
        oceanNode->markDirty(QSGNode::DirtyGeometry);

        // Lines: the graticule and borders share the culling rules.
        auto lines = [&](QSGGeometryNode *node, const Vertices &verts, const QVector<float> &xy, const QVector<float> &depth,
                         const QVector<quint32> &segs, int from, int to) {
            QVector<quint32> keep;
            keep.reserve((to - from) * 2);
            for (int s = from; s < to; ++s) {
                const quint32 a = segs[s * 2], b = segs[s * 2 + 1];
                if (culling) {
                    const bool steadyGlobe = !m_mixed;
                    if (steadyGlobe ? (depth[a] < 0 || depth[b] < 0) : (depth[a] < cullBelow && depth[b] < cullBelow))
                        continue;
                }
                if (std::abs(xy[a * 2] - xy[b * 2]) > seam)
                    continue;
                keep << a << b;
            }
            QSGGeometry *lg = node->geometry();
            lg->allocate(keep.isEmpty() ? 0 : verts.count, keep.size());
            auto *lv = lg->vertexDataAsPoint2D();
            for (int i = 0; i < lg->vertexCount(); ++i)
                lv[i].set(xy[i * 2], xy[i * 2 + 1]);
            std::copy(keep.cbegin(), keep.cend(), lg->indexDataAsUInt());
            node->markDirty(QSGNode::DirtyGeometry);
        };
        lines(gridNode, m_shared->grid, m_gridXY, m_gridDepth, m_shared->gridSegments, 0, m_shared->gridSegments.size() / 2);
        lines(borderNode, m_shared->lines, m_lineXY, m_lineDepth, m_geo->segments, 0, m_geo->waterSegmentStart);

        // Rim of the globe, from this frame's camera, so it stays on the edge
        // of the disc while the globe turns and zooms. While the globe is
        // folding to or from the flat map its edge isn't a circle yet, so
        // there is no rim.
        QSGGeometry *rg = rimNode->geometry();
        const Projection globe = m_current;
        const bool showRim = globe.isGlobe() && !m_mixed;
        const int steps = showRim ? 180 : 0;
        rg->allocate(steps, steps * 2);
        auto *rv = rg->vertexDataAsPoint2D();
        auto *ri = rg->indexDataAsUInt();
        for (int i = 0; i < steps; ++i) {
            const double a = i * 2 * kPi / steps;
            rv[i].set(float(globe.tx + globe.k * std::cos(a)), float(globe.ty + globe.k * std::sin(a)));
            ri[i * 2] = i;
            ri[i * 2 + 1] = (i + 1) % steps;
        }
        rimNode->markDirty(QSGNode::DirtyGeometry);
    }

    if (positions || colours) {
        // Fills: water first, then land. Water is skipped unless it is the
        // layer being shown.
        const bool water = m_region == QLatin1String("water");
        const int first = water ? 0 : m_geo->waterTriangles;
        const auto &tris = m_geo->triangles;
        const quint16 *owner = m_geo->meshPlace.constData();
        QVector<quint32> idx;
        idx.reserve(tris.size() - first * 3);
        for (int t = first * 3; t < tris.size(); t += 3) {
            const quint32 a = tris[t], b = tris[t + 1], c = tris[t + 2];
            if (culling && m_fillDepth[a] < cullBelow && m_fillDepth[b] < cullBelow && m_fillDepth[c] < cullBelow)
                continue;
            if (qAlpha(m_placeColour[owner[a]]) == 0)
                continue;
            idx << a << b << c;
        }
        QSGGeometry *g = fillNode->geometry();
        g->allocate(idx.isEmpty() ? 0 : m_shared->fill.count, idx.size());
        auto *v = g->vertexDataAsColoredPoint2D();
        const quint16 *place = m_geo->meshPlace.constData();
        for (int i = 0; i < g->vertexCount(); ++i) {
            const QRgb c = m_placeColour[place[i]];
            v[i].set(m_fillXY[i * 2], m_fillXY[i * 2 + 1], qRed(c), qGreen(c), qBlue(c), qAlpha(c));
        }
        std::copy(idx.cbegin(), idx.cend(), g->indexDataAsUInt());
        fillNode->markDirty(QSGNode::DirtyGeometry);

        // Dots for places too small to see or hit.
        updateTinyPlaces();
        QSGGeometry *dg = dotNode->geometry();
        constexpr int segs = 16;
        const int perDot = segs * 3 * 2;
        dg->allocate(m_tiny.size() * perDot, 0);
        auto *dv = dg->vertexDataAsColoredPoint2D();
        int n = 0;
        const QRgb ring = premultiplied(blend(m_ocean, m_labelColor, 0.75));
        for (int i : m_tiny) {
            QPointF s;
            m_current.forward(m_geo->place(i).label.x(), m_geo->place(i).label.y(), &s);
            const QRgb fill = m_placeColour[i];
            for (const auto &[radius, c] : {std::pair<double, QRgb>{6.0, ring}, std::pair<double, QRgb>{4.5, fill}}) {
                for (int k = 0; k < segs; ++k) {
                    const double a0 = k * 2 * kPi / segs, a1 = (k + 1) * 2 * kPi / segs;
                    dv[n++].set(float(s.x()), float(s.y()), qRed(c), qGreen(c), qBlue(c), qAlpha(c));
                    dv[n++].set(float(s.x() + radius * std::cos(a0)), float(s.y() + radius * std::sin(a0)), qRed(c), qGreen(c), qBlue(c), qAlpha(c));
                    dv[n++].set(float(s.x() + radius * std::cos(a1)), float(s.y() + radius * std::sin(a1)), qRed(c), qGreen(c), qBlue(c), qAlpha(c));
                }
            }
        }
        dotNode->markDirty(QSGNode::DirtyGeometry);
    }

    // Labels: one text node per place, built when the font, colour or
    // language changes and moved every frame. Hidden labels are parked off
    // screen rather than removed, which keeps a frame cheap.
    if (m_labelsDirty && window()) {
        while (QSGNode *child = labelRoot->firstChild()) {
            labelRoot->removeChildNode(child);
            delete child;
        }
        m_layouts.clear();
        m_labelSize.clear();
        for (int i = 0; i < m_geo->count(); ++i) {
            const QString text = i == 0 ? QString() : m_geo->name(i);
            auto layout = std::make_unique<QTextLayout>(text, m_labelFont);
            layout->beginLayout();
            QTextLine line = layout->createLine();
            if (line.isValid())
                line.setPosition(QPointF(0, 0));
            layout->endLayout();
            QSGTextNode *node = window()->createTextNode();
            node->setColor(m_labelColor);
            if (m_labelOutline.alpha() > 0) {
                node->setTextStyle(QSGTextNode::Outline);
                node->setStyleColor(m_labelOutline);
            }
            node->setRenderType(QSGTextNode::QtRendering);
            if (!text.isEmpty())
                node->addTextLayout(QPointF(0, 0), layout.get());
            labelRoot->appendChildNode(node);
            m_labelSize << QSizeF(line.isValid() ? line.naturalTextWidth() : 0, line.isValid() ? line.height() : 0);
            m_layouts.push_back(std::move(layout));
        }
        m_labelsDirty = false;
    }
    if (labelRoot->childCount() == m_geo->count()) {
        const bool water = m_region == QLatin1String("water");
        const bool show = m_labels && !m_quizMode && !m_mixed && m_t >= 1;
        QVector<int> order;
        if (show) {
            for (int i = 1; i < m_geo->count(); ++i) {
                const Place &p = m_geo->place(i);
                if (water ? p.isWater() : (p.kind == Place::Country && active(i)))
                    order << i;
            }
            std::sort(order.begin(), order.end(), [this](int a, int b) { return m_geo->place(a).size > m_geo->place(b).size; });
        }
        QVector<QRectF> taken;
        QVector<QPointF> placeAt(m_geo->count(), QPointF(-1e6, -1e6));
        // Labels stay clear of the panels and chips laid over the map.
        const QRectF view = boundingRect().adjusted(m_leftInset, m_topInset, -m_rightInset, -m_bottomInset);
        for (int i : order) {
            const Place &p = m_geo->place(i);
            QPointF s;
            if (!m_current.forward(p.label.x(), p.label.y(), &s))
                continue;
            const QSizeF size = m_labelSize.at(i);
            if (!water && std::sqrt(p.size) * pixelsPerDegree(i) < size.width() * 0.55)
                continue;
            const QRectF r(s.x() - size.width() / 2, s.y() - size.height() / 2, size.width(), size.height());
            if (!view.contains(r))
                continue;
            const QRectF padded = r.adjusted(-3, -1, 3, 1);
            if (std::any_of(taken.cbegin(), taken.cend(), [&](const QRectF &t) { return t.intersects(padded); }))
                continue;
            taken << padded;
            placeAt[i] = r.topLeft();
        }
        int i = 0;
        for (QSGNode *child = labelRoot->firstChild(); child; child = child->nextSibling(), ++i) {
            auto *node = static_cast<QSGTextNode *>(child);
            QTransform t;
            t.translate(std::round(placeAt[i].x()), std::round(placeAt[i].y()));
            if (node->matrix() != QMatrix4x4(t))
                node->setMatrix(QMatrix4x4(t));
        }
    }
    return root;
}
