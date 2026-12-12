#ifndef Canvas_h
#define Canvas_h

#include <string>
#include <memory>
#include "glut.h"

//! Canvas represents a 2D window with built-in support for drawing points, circles,
//! and ellipses, as well as receiving and processing window refresh, window resize,
//! mouse button, mouse motion (drag), and keyboard input events.
//! The canvas coordinate system origin is located in the upper left hand corner with
//! the X axis pointing right and the Y axis pointing down.
class Canvas
{
public:
    //! Default destructor.
    virtual ~Canvas();

    //! Create a canvas of a specific initial size displaying the given text string in the title bar.
    void create(GLuint width, GLuint height, const std::string& title);

    //! Receive window resize events.
    virtual void reshape(GLuint width, GLuint height);

    //! Receive a window refresh event and redraw the entire canvas.
    virtual void display() = 0;

    //! Receive and process keyboard input events.
    virtual void onKeyboard(unsigned char key, int x, int y) = 0;

    //! Receive and process mouse button events.
    virtual void onMouseButton(int button, int state, int x, int y) = 0;

    //! Receive and process mouse drag motion events (registered via glutMotionFunc).
    virtual void onMouseMotion(int x, int y);

    //! Access the singleton canvas instance.
    static Canvas& GetInstance();

protected:
    //! Default constructor, protected for singleton object.
    Canvas();
    //! Disable copy constructor for singleton object.
    Canvas(const Canvas&) = delete;
    //! Disable assignment operator for singleton object.
    Canvas& operator=(const Canvas&) = delete;

    //! Trigger a window refresh event to redraw the canvas.
    void refresh();
    //! Clear the canvas to the background color.
    void clear();
    //! Show the canvas on the screen.
    void swapBuffers();

    //! Draw a point on the canvas at the specified location using the given RGB color (0-255).
    void drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue);

    //! Draw a circle on the canvas (original starter signature, default line width).
    void drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue);

    //! Draw a circle with floating-point center/radius and configurable line width.
    void drawCircle(GLfloat cx, GLfloat cy, GLfloat radius,
                    GLubyte red, GLubyte green, GLubyte blue, GLfloat lineWidth);

    //! Draw a rotated ellipse (used for Extra Credit) with configurable line width.
    void drawEllipse(GLfloat cx, GLfloat cy, GLfloat semiMajor, GLfloat semiMinor,
                     GLfloat angleRad, GLubyte red, GLubyte green, GLubyte blue,
                     GLfloat lineWidth = 2.0f);

    //! Draw a status text string at the specified canvas coordinates.
    void drawText(GLint x, GLint y, const std::string& text,
                  GLubyte red = 50, GLubyte green = 50, GLubyte blue = 50);

    //! Set the singleton canvas instance.
    static void SetInstance(Canvas* instance);

protected:
    GLuint _width;
    GLuint _height;
    static std::unique_ptr<Canvas> _instance;
};

#endif // Canvas_h
