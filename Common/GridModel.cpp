#include "GridModel.h"

#include <limits>

namespace Articulus {

void GridModel::initialize(const CoordinateMapper& mapper) {
    const int rows = mapper.getRows();
    const int cols = mapper.getCols();

    m_points.clear();
    m_points.reserve(static_cast<size_t>(rows * cols));

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            m_points.emplace_back(r, c, mapper.gridToCanvas(r, c), false);
        }
    }
}

void GridModel::updatePositions(const CoordinateMapper& mapper) {
    if (m_points.empty()) {
        initialize(mapper);
        return;
    }

    for (auto& pt : m_points) {
        pt.pos = mapper.gridToCanvas(pt.row, pt.col);
    }
}

void GridModel::clearSelection() {
    for (auto& pt : m_points) {
        pt.selected = false;
    }
}

int GridModel::findNearestPoint(double x, double y, double maxDistance) const {
    const Point2D click(x, y);
    const double maxDistSq = maxDistance * maxDistance;

    int nearestIndex = -1;
    double bestDistSq = std::numeric_limits<double>::max();

    for (size_t i = 0; i < m_points.size(); ++i) {
        const double dSq = distanceSquared(m_points[i].pos, click);
        if (dSq < bestDistSq) {
            bestDistSq = dSq;
            nearestIndex = static_cast<int>(i);
        }
    }

    if (nearestIndex >= 0 && bestDistSq <= maxDistSq) {
        return nearestIndex;
    }
    return -1;
}

bool GridModel::togglePointAt(double x, double y, double maxDistance) {
    const int idx = findNearestPoint(x, y, maxDistance);
    if (idx < 0) {
        return false;
    }
    m_points[static_cast<size_t>(idx)].selected =
        !m_points[static_cast<size_t>(idx)].selected;
    return true;
}

void GridModel::setSelected(int index, bool selected) {
    if (index >= 0 && static_cast<size_t>(index) < m_points.size()) {
        m_points[static_cast<size_t>(index)].selected = selected;
    }
}

void GridModel::setSelectedIndices(const std::vector<int>& indices) {
    clearSelection();
    for (int idx : indices) {
        setSelected(idx, true);
    }
}

std::vector<Point2D> GridModel::getSelectedPositions() const {
    std::vector<Point2D> selected;
    for (const auto& pt : m_points) {
        if (pt.selected) {
            selected.push_back(pt.pos);
        }
    }
    return selected;
}

size_t GridModel::getSelectedCount() const {
    size_t count = 0;
    for (const auto& pt : m_points) {
        if (pt.selected) {
            ++count;
        }
    }
    return count;
}

} // namespace Articulus
