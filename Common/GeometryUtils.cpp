#include "GeometryUtils.h"

#include <algorithm>
#include <cmath>

namespace Articulus {

double distance(const Point2D& a, const Point2D& b) {
    return std::sqrt(distanceSquared(a, b));
}

double distanceSquared(const Point2D& a, const Point2D& b) {
    const double dx = a.x - b.x;
    const double dy = a.y - b.y;
    return dx * dx + dy * dy;
}

std::vector<Point2D> deduplicatePoints(const std::vector<Point2D>& points,
                                       double tol) {
    std::vector<Point2D> uniquePts;
    const double tolSq = tol * tol;
    for (const auto& pt : points) {
        bool exists = false;
        for (const auto& u : uniquePts) {
            if (distanceSquared(pt, u) <= tolSq) {
                exists = true;
                break;
            }
        }
        if (!exists) {
            uniquePts.push_back(pt);
        }
    }
    return uniquePts;
}

bool areCollinear(const std::vector<Point2D>& points, double tol) {
    if (points.size() < 3) {
        return true;
    }

    // Find the pair of points with maximum separation to form a stable baseline.
    size_t idxA = 0;
    size_t idxB = 1;
    double maxDistSq = -1.0;
    for (size_t i = 0; i < points.size(); ++i) {
        for (size_t j = i + 1; j < points.size(); ++j) {
            const double d2 = distanceSquared(points[i], points[j]);
            if (d2 > maxDistSq) {
                maxDistSq = d2;
                idxA = i;
                idxB = j;
            }
        }
    }

    const double baseLen = std::sqrt(maxDistSq);
    if (baseLen <= kEpsilon) {
        return true;
    }

    const double ux = (points[idxB].x - points[idxA].x) / baseLen;
    const double uy = (points[idxB].y - points[idxA].y) / baseLen;

    // Measure the maximum perpendicular deviation from the baseline.
    double maxPerpDist = 0.0;
    for (const auto& p : points) {
        const double dx = p.x - points[idxA].x;
        const double dy = p.y - points[idxA].y;
        const double perp = std::fabs(dx * uy - dy * ux);
        if (perp > maxPerpDist) {
            maxPerpDist = perp;
        }
    }

    // Scale-aware collinearity test: deviation must exceed tolerance relative
    // to the baseline span.
    return maxPerpDist <= tol * std::max(1.0, baseLen);
}

bool solveLinearSystem(std::vector<std::vector<double>> A,
                       std::vector<double> b,
                       std::vector<double>& x,
                       double pivotTol) {
    const size_t n = b.size();
    if (n == 0 || A.size() != n) {
        return false;
    }
    for (size_t i = 0; i < n; ++i) {
        if (A[i].size() != n) {
            return false;
        }
    }

    // Forward elimination with partial pivoting.
    for (size_t col = 0; col < n; ++col) {
        size_t pivotRow = col;
        double maxVal = std::fabs(A[col][col]);
        for (size_t row = col + 1; row < n; ++row) {
            const double val = std::fabs(A[row][col]);
            if (val > maxVal) {
                maxVal = val;
                pivotRow = row;
            }
        }

        if (maxVal < pivotTol || !std::isfinite(maxVal)) {
            return false;
        }

        if (pivotRow != col) {
            std::swap(A[col], A[pivotRow]);
            std::swap(b[col], b[pivotRow]);
        }

        const double pivot = A[col][col];
        for (size_t row = col + 1; row < n; ++row) {
            const double factor = A[row][col] / pivot;
            A[row][col] = 0.0;
            for (size_t k = col + 1; k < n; ++k) {
                A[row][k] -= factor * A[col][k];
            }
            b[row] -= factor * b[col];
        }
    }

    // Back substitution.
    x.assign(n, 0.0);
    for (int i = static_cast<int>(n) - 1; i >= 0; --i) {
        double sum = b[static_cast<size_t>(i)];
        for (size_t j = static_cast<size_t>(i) + 1; j < n; ++j) {
            sum -= A[static_cast<size_t>(i)][j] * x[j];
        }
        const double diag = A[static_cast<size_t>(i)][static_cast<size_t>(i)];
        if (std::fabs(diag) < pivotTol) {
            return false;
        }
        x[static_cast<size_t>(i)] = sum / diag;
        if (!std::isfinite(x[static_cast<size_t>(i)])) {
            return false;
        }
    }

    return true;
}

} // namespace Articulus
