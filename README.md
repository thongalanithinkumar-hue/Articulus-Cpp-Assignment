# Articulus Surgical – Software Engineer (C++) Assignment

**Nithin Kumar**

Both programs start with the same 20 × 20 grid. In the first, you draw a circle and the program picks the dots closest to its edge. In the second, you pick the dots and the program fits a circle to them. I also added an option to fit an ellipse.

## Build and run

Open `Articulus_Cpp_Assignment.sln` in Visual Studio 2022 on Windows. The projects use the **Desktop development with C++** workload, MSVC v143 with the x86/x64 tools and libraries, and Windows SDK 10.0.26100.0.

1. Choose **Win32** and either **Debug** or **Release**. The supplied GLUT library is 32-bit.
2. Press **Ctrl + Shift + B** to build both programs.
3. In Solution Explorer, right-click the project you want to try and choose **Set as Startup Project**.
4. Press **F5** to run it. Press **Esc** to close either program.

Both projects use OpenGL, GLU and the GLUT files in `ThirdParty/GLUT/`. The build copies `glut32.dll` into the same folder as the executables, so you can also run them directly from `Debug/` or `Release/`.

## Problem 1 – Circle rasterization

Hold down the left mouse button anywhere on the canvas and drag to set the radius. The circle stays centered exactly where you first clicked, even if you clicked between dots. I added `glutMotionFunc` to the supplied Canvas class so you can see the circle change size as you drag.

When you release the button, the original circle appears in thick blue. Dots within half a grid spacing of its edge turn blue too. Some fall just inside the circle and others just outside it.

The two thin red circles show how far those dots are from the center. The inner circle passes through the nearest selected dot and the outer one passes through the farthest. If the only dot in range is the center itself, or if there are no dots in range, the program keeps the original circle and explains why it skipped the red circles.

Start another drag to clear the previous result.

[See a rasterized circle](Documentation/Screenshots/Circle_Rasterization.png)

## Problem 2 – Best-fit circle and ellipse

Click a gray dot to select it. Click it again to deselect it. Changing the selection removes the old curve, so you can adjust the points and try another fit. Clicking away from the dots leaves everything as it is.

- **G** fits a red circle to at least three points that don’t all lie on one line.
- **E** fits a green ellipse. Try selecting at least five dots around the outline of a tilted oval.
- **C** clears the selection and the curve.

For a first run, try picking dots around a rough circle. Press **G**, then move one of the selected points by deselecting it and choosing a nearby dot. Press **G** again and compare the RMS error at the bottom of the window. A smaller value means the dots lie closer to the fitted circle on average.

I used the Kåsa algebraic least-squares method for the circle fit. The calculation starts by shifting the points to their centroid to keep the numbers smaller. The program then solves a 3 × 3 system using Gaussian elimination with partial pivoting. It reports the RMS distance in pixels after fitting, so the curve can miss some of the selected dots.

[Selected points](Documentation/Screenshots/Selected_Points.png) · [Fitted circle](Documentation/Screenshots/Best_Fit_Circle.png) · [Fitted ellipse](Documentation/Screenshots/Best_Fit_Ellipse.png)

## Finding the code

I kept the grid, coordinate mapping, drawing functions and shared geometry in `Common/`. Each project has its own `MyCanvas.cpp` for mouse and keyboard input. The main calculations are in [CircleRasterizer.cpp](Problem1_CircleRasterization/CircleRasterizer.cpp), [CircleFitter.cpp](Problem2_BestFitCircle/CircleFitter.cpp) and [EllipseFitter.cpp](Extra_Credit/EllipseFitter.cpp).

The [algorithm notes](Documentation/Algorithm_Explanation.md) cover the equations and edge cases in more detail.

## Running the tests

Run either set of commands from the folder containing the solution. The [test suite](Tests/test_algorithms.cpp) checks the grid and fitting calculations without opening a window.

### MSVC (x86 Native Tools Command Prompt for VS 2022)

```bat
cl /nologo /EHsc /W4 /WX /O2 /MD Common\GeometryUtils.cpp Common\CoordinateMapper.cpp Common\GridModel.cpp Problem1_CircleRasterization\CircleRasterizer.cpp Problem2_BestFitCircle\CircleFitter.cpp Extra_Credit\EllipseFitter.cpp Tests\test_algorithms.cpp /Fe:test_algorithms.exe
test_algorithms.exe
```

### g++

```bash
g++ -Wall -Wextra -std=c++11 Common/GeometryUtils.cpp Common/CoordinateMapper.cpp Common/GridModel.cpp Problem1_CircleRasterization/CircleRasterizer.cpp Problem2_BestFitCircle/CircleFitter.cpp Extra_Credit/EllipseFitter.cpp Tests/test_algorithms.cpp -o test_algorithms
./test_algorithms
```

All 36 checks passed in the latest MSVC run. The [testing report](Documentation/Testing_Report.md) records the build environment and tracks the separate GUI checks.
