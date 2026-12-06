#pragma once

#include <QColor>
#include <QElapsedTimer>
#include <QFont>
#include <QQuickItem>
#include <QTimer>
#include <QVariantAnimation>
#include <QVector>
#include <memory>

#include "projection.h"

class GeoData;
class QTextLayout;

// The map: a flat map or a globe drawn from one set of triangles on the
// scene graph. The camera is a Projection; switching region or view animates
// between two cameras, by their parameters when both are the same kind and by
// moving every vertex from one projection to the other when they are not, so
// the flat map folds into the globe rather than cutting to it.
class MapItem : public QQuickItem {
    Q_OBJECT
    Q_PROPERTY(QString view READ view WRITE setView NOTIFY viewChanged)
    Q_PROPERTY(QString region READ region WRITE setRegion NOTIFY regionChanged)
    Q_PROPERTY(bool labels READ labels WRITE setLabels NOTIFY labelsChanged)
    Q_PROPERTY(bool quizMode READ quizMode WRITE setQuizMode NOTIFY quizModeChanged)
    Q_PROPERTY(QStringList scopeIds READ scopeIds WRITE setScopeIds NOTIFY scopeIdsChanged)
    Q_PROPERTY(QStringList foundIds READ foundIds WRITE setFoundIds NOTIFY foundIdsChanged)
    Q_PROPERTY(QString selectedId READ selectedId WRITE setSelectedId NOTIFY selectedIdChanged)
    Q_PROPERTY(QString revealId READ revealId WRITE setRevealId NOTIFY revealIdChanged)
    Q_PROPERTY(QString hoveredId READ hoveredId NOTIFY hoveredIdChanged)
    Q_PROPERTY(bool moving READ moving NOTIFY movingChanged)
    Q_PROPERTY(int namesRevision READ namesRevision WRITE setNamesRevision NOTIFY namesRevisionChanged)

    Q_PROPERTY(qreal leftInset MEMBER m_leftInset WRITE setLeftInset NOTIFY insetsChanged)
    Q_PROPERTY(qreal rightInset MEMBER m_rightInset WRITE setRightInset NOTIFY insetsChanged)
    Q_PROPERTY(qreal topInset MEMBER m_topInset WRITE setTopInset NOTIFY insetsChanged)
    Q_PROPERTY(qreal bottomInset MEMBER m_bottomInset WRITE setBottomInset NOTIFY insetsChanged)
    // Space covered by a panel on the right, avoided when centring a place
    // but not when fitting a region, so opening the panel doesn't move the map.
    Q_PROPERTY(qreal focusRightInset MEMBER m_focusRightInset NOTIFY insetsChanged)

    Q_PROPERTY(QVariantList fillPalette READ fillPalette WRITE setFillPalette NOTIFY styleChanged)
    Q_PROPERTY(QColor oceanColor MEMBER m_ocean WRITE setOceanColor NOTIFY styleChanged)
    Q_PROPERTY(QColor dimColor MEMBER m_dim WRITE setDimColor NOTIFY styleChanged)
    Q_PROPERTY(QColor borderColor MEMBER m_border WRITE setBorderColor NOTIFY styleChanged)
    Q_PROPERTY(QColor graticuleColor MEMBER m_graticule WRITE setGraticuleColor NOTIFY styleChanged)
    Q_PROPERTY(QColor rimColor MEMBER m_rim WRITE setRimColor NOTIFY styleChanged)
    Q_PROPERTY(QColor labelColor MEMBER m_labelColor WRITE setLabelColor NOTIFY styleChanged)
    Q_PROPERTY(QColor accentColor MEMBER m_accent WRITE setAccentColor NOTIFY styleChanged)
    Q_PROPERTY(QColor rightColor MEMBER m_right WRITE setRightColor NOTIFY styleChanged)
    Q_PROPERTY(QColor wrongColor MEMBER m_wrong WRITE setWrongColor NOTIFY styleChanged)
    Q_PROPERTY(QFont labelFont MEMBER m_labelFont WRITE setLabelFont NOTIFY styleChanged)

public:
    explicit MapItem(QQuickItem *parent = nullptr);
    ~MapItem() override;

    // The data every map draws. Set once before QML loads.
    static void setGeoData(const GeoData *geo);

    QString view() const { return m_globe ? QStringLiteral("globe") : QStringLiteral("map"); }
    void setView(const QString &view);
    QString region() const { return m_region; }
    void setRegion(const QString &region);
    bool labels() const { return m_labels; }
    void setLabels(bool on);
    bool quizMode() const { return m_quizMode; }
    void setQuizMode(bool on);
    QStringList scopeIds() const { return m_scopeIds; }
    void setScopeIds(const QStringList &ids);
    QStringList foundIds() const { return m_foundIds; }
    void setFoundIds(const QStringList &ids);
    QString selectedId() const { return m_selectedId; }
    void setSelectedId(const QString &id);
    QString revealId() const { return m_revealId; }
    void setRevealId(const QString &id);
    QString hoveredId() const;
    bool moving() const { return m_moving; }
    int namesRevision() const { return m_namesRevision; }
    void setNamesRevision(int revision);

    void setLeftInset(qreal v);
    void setRightInset(qreal v);
    void setTopInset(qreal v);
    void setBottomInset(qreal v);

    QVariantList fillPalette() const;
    void setFillPalette(const QVariantList &colors);
    void setOceanColor(const QColor &c);
    void setDimColor(const QColor &c);
    void setBorderColor(const QColor &c);
    void setGraticuleColor(const QColor &c);
    void setRimColor(const QColor &c);
    void setLabelColor(const QColor &c);
    void setAccentColor(const QColor &c);
    void setRightColor(const QColor &c);
    void setWrongColor(const QColor &c);
    void setLabelFont(const QFont &f);

    Q_INVOKABLE void flashWrong(const QString &id);
    Q_INVOKABLE void zoomBy(qreal factor);
    Q_INVOKABLE void resetView();
    Q_INVOKABLE void nudge(qreal dx, qreal dy);
    Q_INVOKABLE void focusPlace(const QString &id);
    // The place under a point in item coordinates, or an empty string.
    Q_INVOKABLE QString placeAt(qreal x, qreal y) const;
    // Where a place's label point is on screen, for tests and harnesses.
    Q_INVOKABLE QPointF placePoint(const QString &id) const;

signals:
    void viewChanged();
    void regionChanged();
    void labelsChanged();
    void quizModeChanged();
    void scopeIdsChanged();
    void foundIdsChanged();
    void selectedIdChanged();
    void revealIdChanged();
    void hoveredIdChanged();
    void movingChanged();
    void namesRevisionChanged();
    void insetsChanged();
    void styleChanged();
    void placeClicked(const QString &id);

protected:
    QSGNode *updatePaintNode(QSGNode *old, UpdatePaintNodeData *) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void hoverMoveEvent(QHoverEvent *event) override;
    void hoverLeaveEvent(QHoverEvent *event) override;

private:
    // Per-vertex values that never change, so a frame is only arithmetic.
    struct Vertices {
        int count = 0;
        QVector<float> lam, cell;          // radians; cell is the wrap reference
        QVector<float> eex, eey, mercY;    // flat projections, precomputed by latitude
        QVector<float> ux, uy, uz;         // unit sphere, for the globe
        void build(const float *lonLat, const float *cellLon, int n);
    };
    // A camera position before the user's zoom and pan are applied.
    struct Camera {
        Projection base;
        double zoom = 1;
        QPointF pan;      // flat maps: screen offset; globes: unused
    };

    QRectF contentRect() const;
    Projection resolve(const Camera &c) const;
    Camera fittedCamera(bool globe, const QString &region) const;
    void animateTo(const Camera &target, int duration = 520);
    void finishTransition();
    void clampFlat(Camera &c) const;
    void project(const Vertices &v, const Projection &p, QVector<float> &xy, QVector<float> &depth) const;
    void updatePositions();
    void updateColours();
    bool active(int index) const;
    QColor fillFor(int index) const;
    int placeIndexAt(const QPointF &pos) const;
    void setMoving(bool moving);
    void refreshMoving();
    void markDirty(bool positions, bool colours = false);
    double pixelsPerDegree(int index) const;
    void updateTinyPlaces();

    const GeoData *m_geo = nullptr;
    Vertices m_fill, m_lines, m_ocean_, m_grid;
    QVector<quint32> m_oceanTriangles;
    QVector<quint32> m_gridSegments;

    bool m_globe = false;
    QString m_region = QStringLiteral("world");
    bool m_labels = true;
    bool m_quizMode = false;
    QStringList m_scopeIds, m_foundIds;
    QString m_selectedId, m_revealId;
    QVector<bool> m_scope, m_found;
    int m_selected = -1, m_reveal = -1, m_hovered = -1, m_wrongFlash = -1;
    int m_namesRevision = 0;
    qreal m_leftInset = 0, m_rightInset = 0, m_topInset = 0, m_bottomInset = 0, m_focusRightInset = 0;

    QList<QColor> m_palette;
    QColor m_ocean, m_dim, m_border, m_graticule, m_rim, m_labelColor, m_accent, m_right, m_wrong;
    QFont m_labelFont;

    Camera m_from, m_to;
    double m_t = 1;               // transition progress, eased
    QVariantAnimation m_transition;
    QVariantAnimation m_pulse;
    double m_pulseValue = 0;
    QTimer m_wrongTimer;
    QTimer m_inertia;
    QPointF m_velocity;

    bool m_pressed = false, m_dragging = false;
    QPointF m_pressPos, m_lastPos;
    QElapsedTimer m_lastMove;
    bool m_moving = false;

    // Frame data, rebuilt when dirty.
    bool m_positionsDirty = true, m_coloursDirty = true, m_labelsDirty = true, m_styleDirty = true;
    QVector<float> m_fillXY, m_fillDepth, m_lineXY, m_lineDepth, m_oceanXY, m_oceanDepth, m_gridXY, m_gridDepth;
    QVector<float> m_fromXY, m_fromDepth;   // scratch for vertex transitions
    QVector<QRgb> m_placeColour;
    QVector<int> m_tiny;                    // places drawn as dots
    Projection m_current;                   // resolved camera of the last frame
    bool m_mixed = false;                   // last frame blended two projections

    std::vector<std::unique_ptr<QTextLayout>> m_layouts;
    QVector<QSizeF> m_labelSize;
};
