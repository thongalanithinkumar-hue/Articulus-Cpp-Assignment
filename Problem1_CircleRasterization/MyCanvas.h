#ifndef MyCanvas_h
#define MyCanvas_h

#include "../Common/Canvas.h"
#include "../Common/CoordinateMapper.h"
#include "../Common/GeometryUtils.h"
#include "../Common/GridModel.h"
#include "CircleRasterizer.h"

#include <string>

//! Problem 1: Interactive 20x20 grid circle rasterizer extending Articulus's Canvas.
class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();

    void reshape(GLuint width, GLuint height) override;
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMotion(int x, int y) override;

private:
    void ensureGridInitialized();
    void resetResult();
    void updateRasterization(Articulus::Point2D center, double radius);

    Articulus::CoordinateMapper _mapper;
    Articulus::GridModel _grid;
    bool _gridInitialized;

    bool _isDragging;
    Articulus::Point2D _dragCenter;
    double _previewRadius;

    Articulus::RasterizationResult _result;
    std::string _statusText;
};

#endif // MyCanvas_h
