#include "Canvas.h"
#include <cmath>

namespace {
constexpr GLfloat kDefaultLineWidth = 1.3f;
constexpr GLfloat kPointSize = 10.0f;
}

std::unique_ptr<Canvas> Canvas::_instance;

Canvas::Canvas()
: _width(0)
, _height(0)
{
}

Canvas::~Canvas()
{
}

void Canvas::clear()
{
    glClear(GL_COLOR_BUFFER_BIT);
}

void Canvas::swapBuffers()
{
    glutSwapBuffers();
}

void Canvas::drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue)
{
    cy = static_cast<GLint>(_height) - cy;
    glColor3ub(red, green, blue);
    glBegin(GL_POINTS);
    glVertex2f(cx + 0.5f, cy + 0.5f);
    glEnd();
}

void Canvas::drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue)
{
    drawCircle(static_cast<GLfloat>(cx), static_cast<GLfloat>(cy),
               static_cast<GLfloat>(radius), red, green, blue, kDefaultLineWidth);
}

void Canvas::drawCircle(GLfloat cx, GLfloat cy, GLfloat radius,
                        GLubyte red, GLubyte green, GLubyte blue, GLfloat lineWidth)
{
    if (radius <= 0.0f) {
        return;
    }

    static const int numSlices = 72;
    static const GLfloat deltaAngle = 2.0f * std::atan2f(0.0f, -1.0f) / numSlices;
    const GLfloat glY = static_cast<GLfloat>(_height) - cy;

    glColor3ub(red, green, blue);
    glLineWidth(lineWidth);
    glBegin(GL_LINE_LOOP);
    GLfloat angle = 0.0f;
    for (int i = 0; i < numSlices; ++i, angle += deltaAngle) {
        glVertex2f(cx + 0.5f + radius * std::cosf(angle),
                   glY + 0.5f + radius * std::sinf(angle));
    }
    glEnd();
    glLineWidth(kDefaultLineWidth);
}

void Canvas::drawEllipse(GLfloat cx, GLfloat cy, GLfloat semiMajor, GLfloat semiMinor,
                         GLfloat angleRad, GLubyte red, GLubyte green, GLubyte blue,
                         GLfloat lineWidth)
{
    if (semiMajor <= 0.0f || semiMinor <= 0.0f) {
        return;
    }

    static const int numSlices = 100;
    static const GLfloat deltaAngle = 2.0f * std::atan2f(0.0f, -1.0f) / numSlices;
    const GLfloat cosA = std::cosf(angleRad);
    const GLfloat sinA = std::sinf(angleRad);

    glColor3ub(red, green, blue);
    glLineWidth(lineWidth);
    glBegin(GL_LINE_LOOP);
    GLfloat t = 0.0f;
    for (int i = 0; i < numSlices; ++i, t += deltaAngle) {
        const GLfloat localX = semiMajor * std::cosf(t);
        const GLfloat localY = semiMinor * std::sinf(t);
        // Compute in canvas top-left coordinates, then flip Y to OpenGL coordinates.
        const GLfloat canvasX = cx + localX * cosA - localY * sinA;
        const GLfloat canvasY = cy + localX * sinA + localY * cosA;
        glVertex2f(canvasX + 0.5f, static_cast<GLfloat>(_height) - canvasY + 0.5f);
    }
    glEnd();
    glLineWidth(kDefaultLineWidth);
}

void Canvas::drawText(GLint x, GLint y, const std::string& text,
                      GLubyte red, GLubyte green, GLubyte blue)
{
    const GLint glY = static_cast<GLint>(_height) - y;
    glColor3ub(red, green, blue);
    glRasterPos2i(x, glY);
    for (char ch : text) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, ch);
    }
}

void Canvas::refresh()
{
    glutPostRedisplay();
}

void Canvas::reshape(GLuint width, GLuint height)
{
    _width = (width > 1) ? width : 1;
    _height = (height > 1) ? height : 1;
    glViewport(0, 0, _width, _height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, _width, 0, _height);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void Canvas::onMouseMotion(int /*x*/, int /*y*/)
{
}

Canvas& Canvas::GetInstance()
{
    return *_instance.get();
}

void Canvas::SetInstance(Canvas* instance)
{
    _instance.reset(instance);
}

void DisplayFunc()
{
    Canvas::GetInstance().display();
}

void ReshapeFunc(int width, int height)
{
    Canvas::GetInstance().reshape(static_cast<GLuint>(width), static_cast<GLuint>(height));
}

void MouseFunc(int button, int state, int x, int y)
{
    Canvas::GetInstance().onMouseButton(button, state, x, y);
}

void MotionFunc(int x, int y)
{
    Canvas::GetInstance().onMouseMotion(x, y);
}

void KeyboardFunc(unsigned char key, int x, int y)
{
    Canvas::GetInstance().onKeyboard(key, x, y);
}

void Canvas::create(GLuint width, GLuint height, const std::string& title)
{
    static const GLfloat backColor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    _width = width;
    _height = height;
    glutInitWindowSize(_width, _height);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    glutCreateWindow(title.c_str());
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glClearColor(backColor[0], backColor[1], backColor[2], backColor[3]);
    glEnable(GL_POINT_SMOOTH);
    glPointSize(kPointSize);
    glEnable(GL_LINE_SMOOTH);
    glLineWidth(kDefaultLineWidth);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutDisplayFunc(DisplayFunc);
    glutReshapeFunc(ReshapeFunc);
    glutKeyboardFunc(KeyboardFunc);
    glutMouseFunc(MouseFunc);
    glutMotionFunc(MotionFunc); // Added for Problem 1 continuous circle drag
    Canvas::SetInstance(this);
}
