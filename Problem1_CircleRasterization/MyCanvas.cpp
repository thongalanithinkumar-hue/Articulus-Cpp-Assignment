#include "MyCanvas.h"

#include <cmath>
#include <cstdlib>
#include <sstream>

MyCanvas::MyCanvas()
: _gridInitialized(false)
, _isDragging(false)
, _dragCenter(0.0, 0.0)
, _previewRadius(0.0)
, _statusText("Click and drag anywhere to draw a circle (ESC to exit).")
{
}

MyCanvas::~MyCanvas()
{
}

void MyCanvas::ensureGridInitialized()
{
    if (!_gridInitialized && _width > 0 && _height > 0) {
        _mapper.configure(static_cast<int>(_width), static_cast<int>(_height),
                          Articulus::GridModel::kDefaultRows,
                          Articulus::GridModel::kDefaultCols);
        _grid.initialize(_mapper);
        _gridInitialized = true;
    }
}

void MyCanvas::reshape(GLuint width, GLuint height)
{
    Canvas::reshape(width, height);
    _mapper.configure(static_cast<int>(_width), static_cast<int>(_height),
                      Articulus::GridModel::kDefaultRows,
                      Articulus::GridModel::kDefaultCols);
    if (!_gridInitialized) {
        _grid.initialize(_mapper);
        _gridInitialized = true;
    } else {
        _grid.updatePositions(_mapper);
    }

    if (_result.valid && _result.originalCircle.valid) {
        updateRasterization(_result.originalCircle.center, _result.originalCircle.radius);
    }

    refresh();
}

void MyCanvas::updateRasterization(Articulus::Point2D center, double radius)
{
    _result = Articulus::CircleRasterizer::rasterize(center, radius, _grid, _mapper.getSpacing());
    _grid.setSelectedIndices(_result.selectedIndices);

    std::ostringstream oss;
    if (_result.centerOnly) {
        oss << "Only the center dot is in range. Draw a larger circle to show bounds.";
    } else if (_result.selectedIndices.empty()) {
        oss << "No grid points within circumference band (r=" << std::round(radius) << " px).";
    } else {
        oss << "Selected " << _result.selectedIndices.size()
            << " pts | r=" << std::round(radius)
            << ", r_in=" << std::round(_result.innerCircle.radius)
            << ", r_out=" << std::round(_result.outerCircle.radius);
    }
    _statusText = oss.str();
}

void MyCanvas::resetResult()
{
    _grid.clearSelection();
    _result = Articulus::RasterizationResult();
    _previewRadius = 0.0;
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    ensureGridInitialized();
    if (button != GLUT_LEFT_BUTTON) {
        return;
    }

    if (state == GLUT_DOWN) {
        resetResult();
        _dragCenter = Articulus::Point2D(static_cast<double>(x), static_cast<double>(y));
        _isDragging = true;
        _statusText = "Dragging circle... release mouse button to rasterize.";
        refresh();
    } else if (state == GLUT_UP && _isDragging) {
        _isDragging = false;
        const Articulus::Point2D releasePt(static_cast<double>(x), static_cast<double>(y));
        const double finalRadius = Articulus::distance(_dragCenter, releasePt);
        _previewRadius = 0.0;

        if (finalRadius <= Articulus::kEpsilon) {
            _statusText = "Zero-radius circle ignored. Click and drag to draw.";
            refresh();
            return;
        }

        updateRasterization(_dragCenter, finalRadius);
        refresh();
    }
}

void MyCanvas::onMouseMotion(int x, int y)
{
    if (!_isDragging) {
        return;
    }
    const Articulus::Point2D currentPt(static_cast<double>(x), static_cast<double>(y));
    _previewRadius = Articulus::distance(_dragCenter, currentPt);
    refresh();
}

void MyCanvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/)
{
    if (key == 27) { // ESC
        std::exit(0);
    }
    refresh();
}

void MyCanvas::display()
{
    ensureGridInitialized();
    clear();

    // 1. Draw all 400 grid points (gray if unselected, blue if selected).
    for (const auto& pt : _grid.getPoints()) {
        const GLint px = static_cast<GLint>(std::round(pt.pos.x));
        const GLint py = static_cast<GLint>(std::round(pt.pos.y));
        if (pt.selected) {
            drawPoint(px, py, 15, 90, 230);
        } else {
            drawPoint(px, py, 155, 155, 155);
        }
    }

    // 2. Draw temporary preview circle while dragging.
    if (_isDragging && _previewRadius > Articulus::kEpsilon) {
        drawCircle(static_cast<GLfloat>(_dragCenter.x),
                   static_cast<GLfloat>(_dragCenter.y),
                   static_cast<GLfloat>(_previewRadius),
                   70, 140, 240, 1.5f);
    }

    // 3. Draw finalized original (thick blue) and inner/outer (thin red) circles.
    if (!_isDragging && _result.valid) {
        if (_result.innerCircle.valid) {
            drawCircle(static_cast<GLfloat>(_result.innerCircle.center.x),
                       static_cast<GLfloat>(_result.innerCircle.center.y),
                       static_cast<GLfloat>(_result.innerCircle.radius),
                       215, 35, 35, 1.0f);
        }
        if (_result.outerCircle.valid) {
            drawCircle(static_cast<GLfloat>(_result.outerCircle.center.x),
                       static_cast<GLfloat>(_result.outerCircle.center.y),
                       static_cast<GLfloat>(_result.outerCircle.radius),
                       215, 35, 35, 1.0f);
        }
        if (_result.originalCircle.valid) {
            drawCircle(static_cast<GLfloat>(_result.originalCircle.center.x),
                       static_cast<GLfloat>(_result.originalCircle.center.y),
                       static_cast<GLfloat>(_result.originalCircle.radius),
                       15, 90, 230, 3.0f);
        }
    }

    // 4. Status bar at bottom-left.
    drawText(14, static_cast<GLint>(_height) - 14, _statusText);

    swapBuffers();
}
