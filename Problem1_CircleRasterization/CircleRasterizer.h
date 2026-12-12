#ifndef CIRCLE_RASTERIZER_H
#define CIRCLE_RASTERIZER_H

#include "../Common/GeometryUtils.h"
#include "../Common/GridModel.h"

#include <vector>

namespace Articulus {

struct RasterizationResult {
    Circle originalCircle;
    Circle innerCircle;
    Circle outerCircle;
    std::vector<int> selectedIndices;
    bool centerOnly = false;
    bool valid;

    RasterizationResult() : valid(false) {}
};

// Problem 1: Identifies the grid points that best represent a user-drawn circle
// and computes its inner and outer bounding circles around the original center.
class CircleRasterizer {
public:
    // Rasterizes the circle onto the grid using a half-spacing radial band:
    // a grid point is selected when |distance(point, center) - radius| <= 0.5 * gridSpacing.
    // This selects the closest lattice points around the entire circumference
    // without filling the interior and stays symmetric across all octants.
    static RasterizationResult rasterize(const Point2D& center,
                                         double radius,
                                         const GridModel& grid,
                                         double gridSpacing);
};

} // namespace Articulus

#endif // CIRCLE_RASTERIZER_H
