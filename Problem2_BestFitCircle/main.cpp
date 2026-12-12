#include "MyCanvas.h"

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    MyCanvas* canvas = new MyCanvas();
    canvas->create(720, 720, "Articulus Assignment - Problem 2: Best-Fit Circle (and Ellipse)");
    glutMainLoop();
    return 0;
}
