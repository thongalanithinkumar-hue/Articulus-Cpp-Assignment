#include "CoordinateMapper.h"

#include <algorithm>
#include <cmath>

namespace Articulus {

CoordinateMapper::CoordinateMapper()
    : m_rows(20), m_cols(20), m_startX(0.0), m_startY(0.0), m_spacing(20.0) {}

void CoordinateMapper::configure(int canvasWidth,
                                 int canvasHeight,
                                 int rows,
                                 int cols,
                                 double marginFraction) {
    m_rows = std::max(2, rows);
    m_cols = std::max(2, cols);

    const double w = static_cast<double>(std::max(1, canvasWidth));
    const double h = static_cast<double>(std::max(1, canvasHeight));
    const double margin = std::max(0.0, std::min(0.4, marginFraction));

    const double usableW = w * (1.0 - 2.0 * margin);
    const double usableH = h * (1.0 - 2.0 * margin);

    const double spacingX = usableW / static_cast<double>(m_cols - 1);
    const double spacingY = usableH / static_cast<double>(m_rows - 1);
    m_spacing = std::min(spacingX, spacingY);

    const double gridWidth = m_spacing * static_cast<double>(m_cols - 1);
    const double gridHeight = m_spacing * static_cast<double>(m_rows - 1);

    // Center the grid evenly inside the canvas.
    m_startX = (w - gridWidth) * 0.5;
    m_startY = (h - gridHeight) * 0.5;
}

Point2D CoordinateMapper::gridToCanvas(int row, int col) const {
    return Point2D(
        m_startX + static_cast<double>(col) * m_spacing,
        m_startY + static_cast<double>(row) * m_spacing
    );
}

bool CoordinateMapper::canvasToNearestGrid(double x,
                                           double y,
                                           int& outRow,
                                           int& outCol) const {
    if (m_spacing <= kEpsilon) {
        return false;
    }

    const int col = static_cast<int>(std::round((x - m_startX) / m_spacing));
    const int row = static_cast<int>(std::round((y - m_startY) / m_spacing));

    if (row < 0 || row >= m_rows || col < 0 || col >= m_cols) {
        return false;
    }

    outRow = row;
    outCol = col;
    return true;
}

} // namespace Articulus
