#include "MyCanvas.h"

#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <sstream>

MyCanvas::MyCanvas()
: _gridInitialized(false)
, _fitMode(FitMode::None)
, _statusText("Click grid points to toggle | G: Best-Fit Circle | E: Ellipse (Extra) | C: Clear")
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

    if (_fitMode == FitMode::Circle) {
        fitBestCircle();
    } else if (_fitMode == FitMode::Ellipse) {
        fitBestEllipse();
    } else {
        refresh();
    }
}

void MyCanvas::clearFit()
{
    _fitMode = FitMode::None;
    _fittedCircle = Articulus::Circle();
    _fittedEllipse = Articulus::Ellipse();
}

void MyCanvas::clearAll()
{
    _grid.clearSelection();
    clearFit();
    _statusText = "Grid cleared. Click points to select | G: Circle | E: Ellipse | C: Clear";
    refresh();
}

void MyCanvas::fitBestCircle()
{
    const auto selected = _grid.getSelectedPositions();
    const auto fitRes = Articulus::CircleFitter::fit(selected);

    if (!fitRes.success) {
        _fitMode = FitMode::None;
        _fittedCircle = Articulus::Circle();
        _statusText = fitRes.errorMessage;
        refresh();
        return;
    }

    _fitMode = FitMode::Circle;
    _fittedCircle = fitRes.circle;

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1)
        << "Best-Fit Circle (" << selected.size() << " pts): center=("
        << _fittedCircle.center.x << ", " << _fittedCircle.center.y
        << "), r=" << _fittedCircle.radius
        << " px, RMS=" << fitRes.rmsError << " px";
    _statusText = oss.str();
    refresh();
}

void MyCanvas::fitBestEllipse()
{
    const auto selected = _grid.getSelectedPositions();
    const auto fitRes = Articulus::EllipseFitter::fit(selected);

    if (!fitRes.success) {
        _fitMode = FitMode::None;
        _fittedEllipse = Articulus::Ellipse();
        _statusText = fitRes.errorMessage;
        refresh();
        return;
    }

    _fitMode = FitMode::Ellipse;
    _fittedEllipse = fitRes.ellipse;

    const double angleDeg = _fittedEllipse.angleRad * 180.0 / Articulus::kPi;
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1)
        << "Best-Fit Ellipse (" << selected.size() << " pts): center=("
        << _fittedEllipse.center.x << ", " << _fittedEllipse.center.y
        << "), a=" << _fittedEllipse.semiMajor
        << ", b=" << _fittedEllipse.semiMinor
        << ", angle=" << angleDeg << " deg";
    _statusText = oss.str();
    refresh();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    ensureGridInitialized();
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) {
        return;
    }

    if (_grid.togglePointAt(static_cast<double>(x),
                            static_cast<double>(y),
                            _mapper.getSelectionThreshold())) {
        clearFit();
        std::ostringstream oss;
        oss << "Selected points: " << _grid.getSelectedCount()
            << " | Press G for Best-Fit Circle, E for Ellipse, C to Clear.";
        _statusText = oss.str();
        refresh();
    }
}

void MyCanvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/)
{
    ensureGridInitialized();
    if (key == 'g' || key == 'G') {
        fitBestCircle();
        return;
    }
    if (key == 'e' || key == 'E') {
        fitBestEllipse();
        return;
    }
    if (key == 'c' || key == 'C') {
        clearAll();
        return;
    }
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

    // 2. Draw fitted circle (red) or fitted ellipse (green).
    if (_fitMode == FitMode::Circle && _fittedCircle.valid) {
        drawCircle(static_cast<GLfloat>(_fittedCircle.center.x),
                   static_cast<GLfloat>(_fittedCircle.center.y),
                   static_cast<GLfloat>(_fittedCircle.radius),
                   215, 35, 35, 2.5f);
    } else if (_fitMode == FitMode::Ellipse && _fittedEllipse.valid) {
        drawEllipse(static_cast<GLfloat>(_fittedEllipse.center.x),
                    static_cast<GLfloat>(_fittedEllipse.center.y),
                    static_cast<GLfloat>(_fittedEllipse.semiMajor),
                    static_cast<GLfloat>(_fittedEllipse.semiMinor),
                    static_cast<GLfloat>(_fittedEllipse.angleRad),
                    20, 140, 65, 2.5f);
    }

    // 3. Status bar at bottom-left.
    drawText(14, static_cast<GLint>(_height) - 14, _statusText);

    swapBuffers();
}
