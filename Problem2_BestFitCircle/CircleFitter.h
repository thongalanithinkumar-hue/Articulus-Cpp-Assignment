#ifndef CIRCLE_FITTER_H
#define CIRCLE_FITTER_H

#include "../Common/GeometryUtils.h"

#include <string>
#include <vector>

namespace Articulus {

struct CircleFitResult {
    Circle circle;
    double rmsError;
    bool success;
    std::string errorMessage;

    CircleFitResult() : rmsError(0.0), success(false) {}
};

// Problem 2: Algebraic Least-Squares Circle Fitting (centroid-shifted Kasa
// method solved via 3x3 Gaussian elimination with partial pivoting).
class CircleFitter {
public:
    static CircleFitResult fit(const std::vector<Point2D>& points);
};

} // namespace Articulus

#endif // CIRCLE_FITTER_H
