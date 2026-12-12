#ifndef MyCanvas_h
#define MyCanvas_h

#include "../Common/Canvas.h"
#include "../Common/CoordinateMapper.h"
#include "../Common/GeometryUtils.h"
#include "../Common/GridModel.h"
#include "../Extra_Credit/EllipseFitter.h"
#include "CircleFitter.h"

#include <string>

//! Problem 2 (+ Extra Credit): Interactive 20x20 point selection with
//! G = Best-Fit Circle, E = Best-Fit Ellipse, C = Clear grid.
class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();

    void reshape(GLuint width, GLuint height) override;
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;

private:
    enum class FitMode {
        None,
        Circle,
        Ellipse
    };

    void ensureGridInitialized();
    void clearAll();
    void clearFit();
    void fitBestCircle();
    void fitBestEllipse();

    Articulus::CoordinateMapper _mapper;
    Articulus::GridModel _grid;
    bool _gridInitialized;

    FitMode _fitMode;
    Articulus::Circle _fittedCircle;
    Articulus::Ellipse _fittedEllipse;
    std::string _statusText;
};

#endif // MyCanvas_h
