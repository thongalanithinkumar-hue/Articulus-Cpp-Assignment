#ifndef GEOMETRY_UTILS_H
#define GEOMETRY_UTILS_H

#include <vector>

namespace Articulus {

constexpr double kPi = 3.14159265358979323846;
constexpr double kEpsilon = 1e-9;

struct Point2D {
    double x;
    double y;

    Point2D() : x(0.0), y(0.0) {}
    Point2D(double px, double py) : x(px), y(py) {}
};

struct Circle {
    Point2D center;
    double radius;
    bool valid;

    Circle() : center(0.0, 0.0), radius(0.0), valid(false) {}
    Circle(const Point2D& c, double r, bool v = true)
        : center(c), radius(r), valid(v) {}
};

struct Ellipse {
    Point2D center;
    double semiMajor;
    double semiMinor;
    double angleRad; // Orientation of the major axis in radians
    bool valid;

    Ellipse()
        : center(0.0, 0.0), semiMajor(0.0), semiMinor(0.0),
          angleRad(0.0), valid(false) {}
};

// Euclidean distance between two 2D points.
double distance(const Point2D& a, const Point2D& b);

// Squared Euclidean distance between two 2D points.
double distanceSquared(const Point2D& a, const Point2D& b);

// Removes duplicate points within the given Euclidean tolerance.
std::vector<Point2D> deduplicatePoints(const std::vector<Point2D>& points,
                                       double tol = 1e-6);

// Returns true if all points lie on (or nearly on) a single straight line.
bool areCollinear(const std::vector<Point2D>& points, double tol = 1e-5);

// Solves the dense N x N linear system A * x = b using Gaussian elimination
// with partial pivoting. Returns false if the matrix is singular or unstable.
bool solveLinearSystem(std::vector<std::vector<double>> A,
                       std::vector<double> b,
                       std::vector<double>& x,
                       double pivotTol = 1e-10);

} // namespace Articulus

#endif // GEOMETRY_UTILS_H
