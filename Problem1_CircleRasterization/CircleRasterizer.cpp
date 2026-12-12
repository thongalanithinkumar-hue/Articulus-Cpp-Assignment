#include "CircleRasterizer.h"

#include <cmath>
#include <limits>

namespace Articulus {

RasterizationResult CircleRasterizer::rasterize(const Point2D& center,
                                                double radius,
                                                const GridModel& grid,
                                                double gridSpacing) {
    RasterizationResult result;

    if (!std::isfinite(center.x) || !std::isfinite(center.y) ||
        !std::isfinite(radius) || radius <= kEpsilon ||
        !std::isfinite(gridSpacing) || gridSpacing <= kEpsilon) {
        return result;
    }

    result.originalCircle = Circle(center, radius, true);
    result.valid = true;

    // Half-cell radial band around the ideal circumference.
    const double tolerance = 0.5 * gridSpacing;
    const auto& points = grid.getPoints();

    double minDist = std::numeric_limits<double>::max();
    double maxDist = 0.0;

    for (size_t i = 0; i < points.size(); ++i) {
        const double d = distance(points[i].pos, center);
        const double radialError = std::fabs(d - radius);

        if (radialError <= tolerance) {
            result.selectedIndices.push_back(static_cast<int>(i));
            if (d < minDist) {
                minDist = d;
            }
            if (d > maxDist) {
                maxDist = d;
            }
        }
    }

    // A center hit alone cannot define a positive bounding radius.
    if (!result.selectedIndices.empty() && maxDist <= kEpsilon) {
        result.centerOnly = true;
        result.selectedIndices.clear();
    } else if (!result.selectedIndices.empty()) {
        result.innerCircle = Circle(center, minDist, minDist > kEpsilon);
        result.outerCircle = Circle(center, maxDist, maxDist > kEpsilon);
    }

    return result;
}

} // namespace Articulus
