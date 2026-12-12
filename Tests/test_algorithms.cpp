#include "../Common/CoordinateMapper.h"
#include "../Common/GeometryUtils.h"
#include "../Common/GridModel.h"
#include "../Extra_Credit/EllipseFitter.h"
#include "../Problem1_CircleRasterization/CircleRasterizer.h"
#include "../Problem2_BestFitCircle/CircleFitter.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <iostream>
#include <string>
#include <vector>

using namespace Articulus;

namespace {

int g_passed = 0;
int g_failed = 0;

void check(bool condition, const std::string& testName) {
    if (condition) {
        ++g_passed;
        std::cout << "[PASS] " << testName << "\n";
    } else {
        ++g_failed;
        std::cerr << "[FAIL] " << testName << "\n";
    }
}

bool near(double a, double b, double tol = 1e-4) {
    return std::fabs(a - b) <= tol;
}

void testGridAndMapper() {
    CoordinateMapper mapper;
    mapper.configure(720, 720, 20, 20, 0.10);

    GridModel grid;
    grid.initialize(mapper);

    check(grid.getPoints().size() == 400, "Grid initializes exactly 400 points");
    check(grid.getSelectedCount() == 0, "All 400 grid points start unselected");

    const Point2D p0 = mapper.gridToCanvas(0, 0);
    const Point2D p1 = mapper.gridToCanvas(0, 1);
    check(near(p1.x - p0.x, mapper.getSpacing()), "Grid horizontal spacing is uniform");
    const Point2D last = mapper.gridToCanvas(19, 19);
    check(near(p0.x, 72) && near(p0.y, 72) && near(720 - last.x, 72) && near(720 - last.y, 72),
          "Grid has 10 percent margins on all four sides");
    bool uniform = true;
    for (const auto& pt : grid.getPoints()) {
        uniform = uniform && near(pt.pos.x, 72 + pt.col * (576.0 / 19))
                          && near(pt.pos.y, 72 + pt.row * (576.0 / 19));
    }
    check(uniform, "All grid positions have uniform horizontal and vertical spacing");
    CoordinateMapper wide;
    wide.configure(960, 720);
    check(near(wide.getStartX(), 192) && near(wide.getStartY(), 72) &&
              near(wide.getSpacing(), 576.0 / 19), "Wide viewport keeps the square grid centered");

    // Toggle nearest point and toggle back.
    const Point2D target = mapper.gridToCanvas(10, 10);
    check(grid.togglePointAt(target.x + 2.0, target.y - 2.0, mapper.getSelectionThreshold()),
          "Click near grid point selects it");
    check(grid.getSelectedCount() == 1, "Selected count becomes 1");
    check(grid.togglePointAt(target.x, target.y, mapper.getSelectionThreshold()),
          "Second click toggles point back to gray");
    check(grid.getSelectedCount() == 0, "Selected count returns to 0");

    // Click far away from grid should not toggle anything.
    check(!grid.togglePointAt(0.0, 0.0, mapper.getSelectionThreshold()),
          "Far-away click is ignored");
}

void testProblem1Rasterizer() {
    CoordinateMapper mapper;
    mapper.configure(720, 720, 20, 20, 0.10);
    GridModel grid;
    grid.initialize(mapper);

    // Zero-radius safety check.
    auto zeroRes = CircleRasterizer::rasterize(Point2D(360.0, 360.0), 0.0, grid, mapper.getSpacing());
    check(!zeroRes.valid && zeroRes.selectedIndices.empty(),
          "Problem 1: Zero-radius circle handled safely without crash");

    // Standard centered circle.
    const double r = mapper.getSpacing() * 5.0;
    const Point2D center(360.5, 361.2); // Unsnapped center
    auto res = CircleRasterizer::rasterize(center, r, grid, mapper.getSpacing());
    check(res.valid, "Problem 1: Standard circle rasterization succeeds");
    std::vector<int> expected;
    double minD = std::numeric_limits<double>::max(), maxD = 0.0;
    for (size_t i = 0; i < grid.getPoints().size(); ++i) {
        const auto& p = grid.getPoints()[i].pos;
        const double d = std::hypot(p.x - center.x, p.y - center.y);
        if (std::fabs(d - r) <= 0.5 * mapper.getSpacing()) {
            expected.push_back(static_cast<int>(i));
            minD = std::min(minD, d);
            maxD = std::max(maxD, d);
        }
    }
    auto actual = res.selectedIndices;
    std::sort(actual.begin(), actual.end());
    check(!expected.empty() && actual == expected, "Problem 1: Selects exactly the radial band");
    check(res.innerCircle.valid && res.outerCircle.valid,
          "Problem 1: Inner and outer bounding circles are valid");
    check(near(res.innerCircle.radius, minD, 1e-10) && near(res.outerCircle.radius, maxD, 1e-10),
          "Problem 1: Bounding radii match independent distance extrema");
    const auto sameCenter = [&](const Circle& c) {
        return c.center.x == center.x && c.center.y == center.y;
    };
    check(sameCenter(res.originalCircle) && sameCenter(res.innerCircle) && sameCenter(res.outerCircle),
          "Problem 1: All three circles share the exact unsnapped center");
    const auto tiny = CircleRasterizer::rasterize(mapper.gridToCanvas(0, 0), 1.0, grid, mapper.getSpacing());
    check(tiny.valid && tiny.originalCircle.valid && tiny.originalCircle.radius == 1.0 &&
              tiny.centerOnly && tiny.selectedIndices.empty() && !tiny.innerCircle.valid && !tiny.outerCircle.valid,
          "Problem 1: Tiny center-only hit preserves the original circle and omits bounds");
    const auto large = CircleRasterizer::rasterize(center, 1e6, grid, mapper.getSpacing());
    check(large.valid && !large.centerOnly && large.selectedIndices.empty() &&
              !large.innerCircle.valid && !large.outerCircle.valid, "Problem 1: Huge circle misses the grid safely");
    const auto partial = CircleRasterizer::rasterize(Point2D(-10, -10), 250, grid, mapper.getSpacing());
    check(partial.valid && !partial.selectedIndices.empty() && partial.innerCircle.valid && partial.outerCircle.valid,
          "Problem 1: Off-canvas center can still intersect the grid");

    // Circle far outside the grid -> empty selection handled safely.
    auto outsideRes = CircleRasterizer::rasterize(Point2D(5000.0, 5000.0), 10.0, grid, mapper.getSpacing());
    check(outsideRes.valid && outsideRes.selectedIndices.empty() &&
              !outsideRes.innerCircle.valid && !outsideRes.outerCircle.valid,
          "Problem 1: Empty selection handled safely");
}

void testProblem2CircleFitter() {
    // 0, 1, 2 points.
    check(!CircleFitter::fit({}).success, "Problem 2: Rejects 0 points");
    check(!CircleFitter::fit({Point2D(10, 10)}).success, "Problem 2: Rejects 1 point");
    check(!CircleFitter::fit({Point2D(10, 10), Point2D(20, 20)}).success, "Problem 2: Rejects 2 points");

    // Repeated points (< 3 unique).
    check(!CircleFitter::fit({Point2D(10, 10), Point2D(10, 10), Point2D(20, 20)}).success,
          "Problem 2: Rejects repeated points with < 3 unique locations");

    // Collinear points.
    check(!CircleFitter::fit({Point2D(0, 0), Point2D(50, 50), Point2D(100, 100), Point2D(150, 150)}).success,
          "Problem 2: Rejects collinear points");

    check(!CircleFitter::fit({{0, 0}, {50, 1e-6}, {100, 0}}).success,
          "Problem 2: Rejects nearly collinear points");
    const auto nanFit = CircleFitter::fit({{0, 0}, {1, 0}, {0, 1}, {std::numeric_limits<double>::quiet_NaN(), 1}});
    const auto infFit = CircleFitter::fit({{0, 0}, {1, 0}, {0, 1}, {1, std::numeric_limits<double>::infinity()}});
    check(!nanFit.success && nanFit.errorMessage.find("finite") != std::string::npos,
          "Problem 2: Rejects NaN x with a finite-coordinate diagnostic");
    check(!infFit.success && infFit.errorMessage.find("finite") != std::string::npos,
          "Problem 2: Rejects infinite y with a finite-coordinate diagnostic");

    // Exact circle recovery: center (320, 240), radius 125.
    std::vector<Point2D> circlePts;
    const double cx = 320.0, cy = 240.0, r = 125.0;
    for (int i = 0; i < 12; ++i) {
        const double ang = 2.0 * kPi * i / 12.0;
        circlePts.emplace_back(cx + r * std::cos(ang), cy + r * std::sin(ang));
    }
    auto fitRes = CircleFitter::fit(circlePts);
    check(fitRes.success &&
              near(fitRes.circle.center.x, cx, 1e-3) &&
              near(fitRes.circle.center.y, cy, 1e-3) &&
              near(fitRes.circle.radius, r, 1e-3) &&
              fitRes.rmsError < 1e-6,
          "Problem 2: Recovers exact circle center and radius");

    // Noisy points on a circle.
    std::vector<Point2D> noisyPts = circlePts;
    noisyPts[0].x += 1.5;
    noisyPts[3].y -= 1.2;
    auto noisyRes = CircleFitter::fit(noisyPts);
    check(noisyRes.success &&
              near(noisyRes.circle.center.x, cx, 2.0) &&
              near(noisyRes.circle.center.y, cy, 2.0) &&
              near(noisyRes.circle.radius, r, 2.0),
          "Problem 2: Fits noisy points accurately");
    noisyPts.push_back(noisyPts.front());
    noisyPts.push_back(noisyPts[3]);
    const auto repeated = CircleFitter::fit(noisyPts);
    check(repeated.success && noisyRes.success &&
              near(repeated.circle.center.x, noisyRes.circle.center.x, 1e-10) &&
              near(repeated.circle.center.y, noisyRes.circle.center.y, 1e-10) &&
              near(repeated.circle.radius, noisyRes.circle.radius, 1e-10) &&
              near(repeated.rmsError, noisyRes.rmsError, 1e-10),
          "Problem 2: Duplicate samples do not change a valid noisy fit or RMS");
}

void testExtraCreditEllipseFitter() {
    check(!EllipseFitter::fit({{0, 0}, {1, 1}, {2, 2}, {3, 3}, {4, 4}}).success,
          "Extra Credit: Rejects five collinear points");
    // Fewer than 5 points.
    check(!EllipseFitter::fit({Point2D(0, 0), Point2D(10, 0), Point2D(10, 10), Point2D(0, 10)}).success,
          "Extra Credit: Rejects fewer than 5 points");

    // Rotated ellipse: center (400, 350), a = 150, b = 75, angle = 30 deg.
    const double cx = 400.0, cy = 350.0, a = 150.0, b = 75.0;
    const double angle = 30.0 * kPi / 180.0;
    const double cosA = std::cos(angle);
    const double sinA = std::sin(angle);

    std::vector<Point2D> ellipsePts;
    for (int i = 0; i < 16; ++i) {
        const double t = 2.0 * kPi * i / 16.0;
        const double lx = a * std::cos(t);
        const double ly = b * std::sin(t);
        ellipsePts.emplace_back(cx + lx * cosA - ly * sinA,
                                cy + lx * sinA + ly * cosA);
    }

    auto res = EllipseFitter::fit(ellipsePts);
    check(res.success &&
              near(res.ellipse.center.x, cx, 1e-2) &&
              near(res.ellipse.center.y, cy, 1e-2) &&
              near(res.ellipse.semiMajor, a, 1e-2) &&
              near(res.ellipse.semiMinor, b, 1e-2) &&
              near(res.ellipse.angleRad, angle, 1e-2),
          "Extra Credit: Recovers rotated ellipse center, axes, and angle");

    // Vertical ellipse: a = 120 along Y, b = 50 along X.
    std::vector<Point2D> vertPts;
    for (int i = 0; i < 12; ++i) {
        const double t = 2.0 * kPi * i / 12.0;
        vertPts.emplace_back(200.0 + 50.0 * std::cos(t), 250.0 + 120.0 * std::sin(t));
    }
    auto vertRes = EllipseFitter::fit(vertPts);
    check(vertRes.success &&
              near(vertRes.ellipse.center.x, 200.0, 1e-2) &&
              near(vertRes.ellipse.center.y, 250.0, 1e-2) &&
              near(vertRes.ellipse.semiMajor, 120.0, 1e-2) &&
              near(vertRes.ellipse.semiMinor, 50.0, 1e-2),
          "Extra Credit: Recovers vertical ellipse parameters");
}

} // namespace

int main() {
    testGridAndMapper();
    testProblem1Rasterizer();
    testProblem2CircleFitter();
    testExtraCreditEllipseFitter();

    std::cout << "\nSummary: " << g_passed << " passed, " << g_failed << " failed.\n";
    return (g_failed == 0) ? 0 : 1;
}
