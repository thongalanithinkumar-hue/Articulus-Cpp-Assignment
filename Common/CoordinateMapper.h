#ifndef COORDINATE_MAPPER_H
#define COORDINATE_MAPPER_H

#include "GeometryUtils.h"

namespace Articulus {

// Maps between logical grid indices (row, col) and canvas pixel coordinates.
// Uses uniform spacing so circles remain geometrically round on any aspect ratio.
class CoordinateMapper {
public:
    CoordinateMapper();

    void configure(int canvasWidth,
                   int canvasHeight,
                   int rows = 20,
                   int cols = 20,
                   double marginFraction = 0.10);

    Point2D gridToCanvas(int row, int col) const;

    // Converts canvas coordinates to the nearest grid index if within the
    // valid grid range. Returns false if the mapper is not configured.
    bool canvasToNearestGrid(double x, double y, int& outRow, int& outCol) const;

    int getRows() const { return m_rows; }
    int getCols() const { return m_cols; }
    double getStartX() const { return m_startX; }
    double getStartY() const { return m_startY; }
    double getSpacing() const { return m_spacing; }

    // Maximum click distance from a grid point center to register a selection.
    double getSelectionThreshold() const { return m_spacing * 0.42; }

private:
    int m_rows;
    int m_cols;
    double m_startX;
    double m_startY;
    double m_spacing;
};

} // namespace Articulus

#endif // COORDINATE_MAPPER_H
