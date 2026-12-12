#ifndef ELLIPSE_FITTER_H
#define ELLIPSE_FITTER_H

#include "../Common/GeometryUtils.h"

#include <string>
#include <vector>

namespace Articulus {

struct EllipseFitResult {
    Ellipse ellipse;
    bool success;
    std::string errorMessage;

    EllipseFitResult() : success(false) {}
};

// Extra Credit: Direct Least-Squares Ellipse Fitting (Fitzgibbon-Pilu-Fisher
// with Halir & Flusser numerically stable 3x3 reduced eigensystem).
// Pure C++ implementation with zero third-party libraries.
class EllipseFitter {
public:
    static EllipseFitResult fit(const std::vector<Point2D>& points);
};

} // namespace Articulus

#endif // ELLIPSE_FITTER_H
