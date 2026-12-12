#include "CircleFitter.h"

#include <cmath>
#include <vector>

namespace Articulus {

CircleFitResult CircleFitter::fit(const std::vector<Point2D>& points) {
    CircleFitResult result;

    if (points.empty()) {
        result.errorMessage = "No points selected. Select at least 3 non-collinear points.";
        return result;
    }

    for (const auto& p : points) {
        if (!std::isfinite(p.x) || !std::isfinite(p.y)) {
            result.errorMessage = "Point coordinates must be finite (no NaN or infinity).";
            return result;
        }
    }

    // Deduplicate repeated points before checking count and conditioning.
    const std::vector<Point2D> uniquePts = deduplicatePoints(points);
    if (uniquePts.size() < 3) {
        result.errorMessage = "Insufficient distinct points. Select at least 3 non-collinear points.";
        return result;
    }

    if (areCollinear(uniquePts)) {
        result.errorMessage = "Selected points are collinear or nearly collinear; cannot fit a circle.";
        return result;
    }

    // Shift coordinates to the centroid (mx, my) to improve numerical conditioning
    // of the 3x3 normal equations.
    const size_t n = uniquePts.size();
    double mx = 0.0;
    double my = 0.0;
    for (const auto& p : uniquePts) {
        mx += p.x;
        my += p.y;
    }
    mx /= static_cast<double>(n);
    my /= static_cast<double>(n);

    // Accumulate normal equation terms for:
    //   u^2 + v^2 + A*u + B*v + C = 0
    // where (u, v) = (x - mx, y - my).
    double suu = 0.0, suv = 0.0, svv = 0.0;
    double su = 0.0, sv = 0.0;
    double suzz = 0.0, svzz = 0.0, szz = 0.0;

    for (const auto& p : uniquePts) {
        const double u = p.x - mx;
        const double v = p.y - my;
        const double z = u * u + v * v;

        suu += u * u;
        suv += u * v;
        svv += v * v;
        su += u;
        sv += v;
        suzz += u * z;
        svzz += v * z;
        szz += z;
    }

    std::vector<std::vector<double>> M = {
        {suu, suv, su},
        {suv, svv, sv},
        {su,  sv,  static_cast<double>(n)}
    };
    std::vector<double> rhs = {-suzz, -svzz, -szz};
    std::vector<double> sol;

    if (!solveLinearSystem(M, rhs, sol)) {
        result.errorMessage = "Numerical instability encountered (points may be nearly collinear).";
        return result;
    }

    const double A = sol[0];
    const double B = sol[1];
    const double C = sol[2];

    const double uc = -0.5 * A;
    const double vc = -0.5 * B;
    const double rSq = 0.25 * (A * A + B * B) - C;

    if (!std::isfinite(uc) || !std::isfinite(vc) || !std::isfinite(rSq) || rSq <= kEpsilon) {
        result.errorMessage = "Degenerate fit: computed radius is invalid.";
        return result;
    }

    const double radius = std::sqrt(rSq);
    if (!std::isfinite(radius) || radius > 1e6) {
        result.errorMessage = "Unstable fit: points are nearly collinear (radius too large).";
        return result;
    }

    const Point2D center(uc + mx, vc + my);
    if (!std::isfinite(center.x) || !std::isfinite(center.y)) {
        result.errorMessage = "Computed circle center is not finite.";
        return result;
    }

    // Compute RMS radial error across the unique points.
    double sumSqErr = 0.0;
    for (const auto& p : uniquePts) {
        const double err = distance(p, center) - radius;
        sumSqErr += err * err;
    }

    const double rms = std::sqrt(sumSqErr / static_cast<double>(n));
    if (!std::isfinite(rms)) {
        result.errorMessage = "Computed RMS error is not finite.";
        return result;
    }
    result.circle = Circle(center, radius, true);
    result.rmsError = rms;
    result.success = true;
    return result;
}

} // namespace Articulus
