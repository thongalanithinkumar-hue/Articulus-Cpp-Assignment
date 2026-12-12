#ifndef GRID_MODEL_H
#define GRID_MODEL_H

#include "CoordinateMapper.h"
#include "GeometryUtils.h"

#include <cstddef>
#include <vector>

namespace Articulus {

struct GridPoint {
    int row;
    int col;
    Point2D pos;
    bool selected;

    GridPoint() : row(0), col(0), pos(0.0, 0.0), selected(false) {}
    GridPoint(int r, int c, const Point2D& p, bool sel = false)
        : row(r), col(c), pos(p), selected(sel) {}
};

// Centralized state store for the 20 x 20 (400-point) grid.
class GridModel {
public:
    static constexpr int kDefaultRows = 20;
    static constexpr int kDefaultCols = 20;

    GridModel() = default;

    // Populates all rows * cols points in unselected (gray) state.
    void initialize(const CoordinateMapper& mapper);

    // Recomputes pixel coordinates on window resize without losing selections.
    void updatePositions(const CoordinateMapper& mapper);

    // Resets all grid points to unselected (gray).
    void clearSelection();

    // Linear O(N) scan returning the index of the nearest point within
    // maxDistance, or -1 if no point is close enough.
    int findNearestPoint(double x, double y, double maxDistance) const;

    // Toggles selection state of the nearest point within maxDistance.
    // Returns true if a point was toggled.
    bool togglePointAt(double x, double y, double maxDistance);

    void setSelected(int index, bool selected);
    void setSelectedIndices(const std::vector<int>& indices);

    std::vector<Point2D> getSelectedPositions() const;
    size_t getSelectedCount() const;
    const std::vector<GridPoint>& getPoints() const { return m_points; }

private:
    std::vector<GridPoint> m_points;
};

} // namespace Articulus

#endif // GRID_MODEL_H
