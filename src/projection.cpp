#include "projection.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kRad = kPi / 180.0;

// Equal Earth (Šavrič, Patterson and Jenny, 2018).
constexpr double A1 = 1.340264, A2 = -0.081106, A3 = 0.000893, A4 = 0.003796;
const double M = std::sqrt(3.0) / 2.0;

double wrap(double lam) {
    if (lam > kPi)
        lam -= 2 * kPi;
    else if (lam < -kPi)
        lam += 2 * kPi;
    return lam;
}

} // namespace

double Projection::equalEarthX(double ph) {
    const double l = std::asin(M * std::sin(ph)), l2 = l * l, l6 = l2 * l2 * l2;
    return std::cos(l) / (M * (A1 + 3 * A2 * l2 + l6 * (7 * A3 + 9 * A4 * l2)));
}

double Projection::equalEarthY(double ph) {
    const double l = std::asin(M * std::sin(ph)), l2 = l * l, l6 = l2 * l2 * l2;
    return l * (A1 + A2 * l2 + l6 * (A3 + A4 * l2));
}

double Projection::mercatorY(double ph) {
    const double limit = kMaxMercatorLat * kRad;
    ph = std::clamp(ph, -limit, limit);
    return std::log(std::tan(kPi / 4 + ph / 2));
}

void Projection::rotate(double &lam, double &ph) const {
    lam = wrap(lam + lambda * kRad);
    if (phi == 0)
        return;
    const double dp = phi * kRad, cdp = std::cos(dp), sdp = std::sin(dp);
    const double cosPh = std::cos(ph), x = std::cos(lam) * cosPh, y = std::sin(lam) * cosPh, z = std::sin(ph);
    const double kk = z * cdp + x * sdp;
    lam = std::atan2(y, x * cdp - z * sdp);
    ph = std::asin(std::clamp(kk, -1.0, 1.0));
}

void Projection::unrotate(double &lam, double &ph) const {
    if (phi != 0) {
        const double dp = phi * kRad, cdp = std::cos(dp), sdp = std::sin(dp);
        const double cosPh = std::cos(ph), x = std::cos(lam) * cosPh, y = std::sin(lam) * cosPh, z = std::sin(ph);
        lam = std::atan2(y, x * cdp + z * sdp);
        ph = std::asin(std::clamp(z * cdp - x * sdp, -1.0, 1.0));
    }
    lam = wrap(lam - lambda * kRad);
}

double Projection::millerY(double ph) {
    return 1.25 * std::log(std::tan(kPi / 4 + 0.4 * ph));
}

bool Projection::raw(double lam, double ph, double &x, double &y) const {
    switch (kind) {
    case Miller:
        x = lam;
        y = millerY(ph);
        return true;
    case EqualEarth:
        x = lam * equalEarthX(ph);
        y = equalEarthY(ph);
        return true;
    case Mercator:
        x = lam;
        y = mercatorY(ph);
        return true;
    case Orthographic: {
        const double cosPh = std::cos(ph);
        x = cosPh * std::sin(lam);
        y = std::sin(ph);
        if (cosPh * std::cos(lam) >= 0)
            return true;
        const double r = std::hypot(x, y);
        if (r > 0) {
            x /= r;
            y /= r;
        }
        return false;
    }
    }
    return false;
}

bool Projection::rawInverse(double x, double y, double &lam, double &ph) const {
    switch (kind) {
    case Miller:
        lam = x;
        ph = 2.5 * std::atan(std::exp(0.8 * y)) - 0.625 * kPi;
        return std::abs(lam) <= kPi + 1e-9 && std::abs(ph) <= kPi / 2 + 1e-9;
    case EqualEarth: {
        double l = y, l2 = l * l, l6 = l2 * l2 * l2;
        for (int i = 0; i < 12; ++i) {
            const double fy = l * (A1 + A2 * l2 + l6 * (A3 + A4 * l2)) - y;
            const double fpy = A1 + 3 * A2 * l2 + l6 * (7 * A3 + 9 * A4 * l2);
            const double delta = fy / fpy;
            l -= delta;
            l2 = l * l;
            l6 = l2 * l2 * l2;
            if (std::abs(delta) < 1e-12)
                break;
        }
        lam = M * x * (A1 + 3 * A2 * l2 + l6 * (7 * A3 + 9 * A4 * l2)) / std::cos(l);
        ph = std::asin(std::clamp(std::sin(l) / M, -1.0, 1.0));
        return std::abs(lam) <= kPi + 1e-9 && std::abs(ph) <= kPi / 2;
    }
    case Mercator:
        lam = x;
        ph = 2 * std::atan(std::exp(y)) - kPi / 2;
        return std::abs(lam) <= kPi + 1e-9;
    case Orthographic: {
        const double r2 = x * x + y * y;
        if (r2 > 1)
            return false;
        lam = std::atan2(x, std::sqrt(1 - r2));
        ph = std::asin(std::clamp(y, -1.0, 1.0));
        return true;
    }
    }
    return false;
}

bool Projection::forward(double lon, double lat, QPointF *out) const {
    double lam = lon * kRad, ph = lat * kRad;
    rotate(lam, ph);
    double x = 0, y = 0;
    const bool visible = raw(lam, ph, x, y);
    if (out)
        *out = QPointF(tx + k * x, ty - k * y);
    return visible;
}

bool Projection::inverse(const QPointF &screen, double *lon, double *lat) const {
    if (k <= 0)
        return false;
    double lam = 0, ph = 0;
    if (!rawInverse((screen.x() - tx) / k, (ty - screen.y()) / k, lam, ph))
        return false;
    unrotate(lam, ph);
    *lon = lam / kRad;
    *lat = ph / kRad;
    return true;
}

void Projection::fit(const QRectF &rect, const QVector<QPointF> &lonLat) {
    double x0 = std::numeric_limits<double>::max(), y0 = x0, x1 = -x0, y1 = -x0;
    for (const QPointF &p : lonLat) {
        double lam = p.x() * kRad, ph = p.y() * kRad;
        rotate(lam, ph);
        double x = 0, y = 0;
        if (!raw(lam, ph, x, y) && kind == Orthographic)
            continue;
        x0 = std::min(x0, x);
        x1 = std::max(x1, x);
        y0 = std::min(y0, y);
        y1 = std::max(y1, y);
    }
    if (x1 <= x0 || y1 <= y0 || rect.width() <= 0 || rect.height() <= 0)
        return;
    k = std::min(rect.width() / (x1 - x0), rect.height() / (y1 - y0));
    tx = rect.center().x() - k * (x0 + x1) / 2;
    ty = rect.center().y() + k * (y0 + y1) / 2;
}

QVector<QPointF> Projection::boxOutline(double west, double south, double east, double north, double step) {
    QVector<QPointF> out;
    for (double lon = west; lon <= east; lon += step) {
        out.append({lon, south});
        out.append({lon, north});
    }
    for (double lat = south; lat <= north; lat += step) {
        out.append({west, lat});
        out.append({east, lat});
    }
    out.append({east, north});
    return out;
}
