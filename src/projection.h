#pragma once

#include <QPointF>
#include <QRectF>
#include <QVector>

// The three map projections the app draws with, forward and inverse. Raw
// formulas follow d3-geo (ISC, Mike Bostock), which the original web version
// of this app used, so the maps look the same.
//
// Angles are in degrees at the API and radians inside. Screen coordinates are
// x = tx + k * rawX, y = ty - k * rawY.
struct Projection {
    // Miller is the rectangular world map; Equal Earth is the oval one the
    // world passes through on its way to the globe.
    enum Kind { EqualEarth, Mercator, Miller, Orthographic };

    Kind kind = EqualEarth;
    // Rotation as d3's rotate([lambda, phi]): the globe is centred on
    // (-lambda, -phi), and a flat map's seam sits at 180 - lambda.
    double lambda = 0;
    double phi = 0;
    double k = 1;
    double tx = 0;
    double ty = 0;

    bool isGlobe() const { return kind == Orthographic; }
    double centreLon() const { return -lambda; }
    double centreLat() const { return -phi; }

    // Rotates a point into the projection's frame. Both in radians.
    void rotate(double &lam, double &ph) const;
    void unrotate(double &lam, double &ph) const;

    // Raw projected coordinates of an already-rotated point. For the globe,
    // returns false for the far side, and clamps the point onto the rim.
    bool raw(double lam, double ph, double &x, double &y) const;
    bool rawInverse(double x, double y, double &lam, double &ph) const;

    // Degrees in, screen pixels out. False when the point is on the far side
    // of the globe.
    bool forward(double lon, double lat, QPointF *out) const;
    // Screen pixels in, degrees out. False when the point is off the globe.
    bool inverse(const QPointF &screen, double *lon, double *lat) const;

    // Scales and centres so the lon/lat points fill the rectangle.
    void fit(const QRectF &rect, const QVector<QPointF> &lonLat);
    // The outline of a lon/lat box, densely sampled, for fit().
    static QVector<QPointF> boxOutline(double west, double south, double east, double north, double step = 2);

    static double equalEarthX(double ph);   // multiplier of lambda
    static double equalEarthY(double ph);
    static double mercatorY(double ph);     // clamped to +/-85 degrees
    static double millerY(double ph);       // finite at the poles

    static constexpr double kMaxMercatorLat = 85.0;
};
