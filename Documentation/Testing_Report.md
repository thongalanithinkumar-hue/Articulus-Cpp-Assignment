# Testing Report

## 1. Automated C++ Unit Test Results (`Tests/test_algorithms.cpp`)

**36 of 36 automated checks passed** with exit code 0. MSVC v143 compiled the Win32 tests with `/EHsc /W4 /WX /O2 /MD` and produced zero warnings and zero errors. The table groups related assertions.

I rebuilt both programs from a clean extraction of the submission archive using Visual Studio 2022, MSVC v143 and Windows SDK 10.0.26100.0. Debug and Release both built for Win32 with zero warnings and zero errors. Both builds copied `glut32.dll` next to the executables. The SHA-256 hashes matched the original DLL in `ThirdParty/GLUT/`. The final build and tests used the installed v143 libraries without a linker workaround.

| Category | Test Case | Expected Result | Status |
| :--- | :--- | :--- | :--- |
| Grid & Mapper | Initialize 20 × 20 grid | Exactly 400 points, all unselected | Pass |
| Grid & Mapper | Spacing and centering | Uniform positions on both axes, 10% square margins and centered wide layout | Pass |
| Grid & Mapper | Point click toggle | Near click selects; second click deselects | Pass |
| Grid & Mapper | Far-away click | Ignored; selection count unchanged | Pass |
| Problem 1 | Zero-radius circle | Handled safely with no crash or selection | Pass |
| Problem 1 | Standard unsnapped circle | Selected indices exactly match the symmetric radial band | Pass |
| Problem 1 | Tiny center-only hit | Original circle retained, selection empty and no bounds | Pass |
| Problem 1 | Huge circle and off-canvas center | Empty or partial selection as appropriate | Pass |
| Problem 1 | Inner & outer bounding circles | Valid circles centered on original center, $r_{\text{in}} \le r_{\text{out}}$ | Pass |
| Problem 1 | Circle outside grid | Empty selection handled safely without crash | Pass |
| Problem 2 | 0, 1, or 2 points | Rejected with clear error message | Pass |
| Problem 2 | Repeated points (< 3 unique) | Deduplicated and rejected safely | Pass |
| Problem 2 | Collinear and nearly collinear points | Rejected safely | Pass |
| Problem 2 | NaN and infinity | Rejected with finite-coordinate diagnostics | Pass |
| Problem 2 | Repeated noisy samples | Fit and RMS unchanged | Pass |
| Extra Credit | Five collinear points | Rejected safely | Pass |
| Problem 2 | Exact circle points | Recovers center and radius within $10^{-3}$ px, RMS $< 10^{-6}$ | Pass |
| Problem 2 | Noisy circle points | Stable least-squares circle recovery | Pass |
| Extra Credit | Fewer than 5 points | Rejected safely | Pass |
| Extra Credit | Rotated ellipse ($30^\circ$) | Recovers center, major/minor axes, and angle | Pass |
| Extra Credit | Vertical ellipse | Recovers center and swapped major/minor axes | Pass |

## 2. Windows GUI checks

I used a temporary test driver to send mouse and keyboard events through the application callbacks. Both programs ran in 720 × 720 GLUT windows. The driver read the OpenGL frame buffer before each buffer swap and recorded the status text. These checks verify the rendered results at the sampled positions. They do not measure how smooth a physical mouse drag feels.

| Check | What happened | Result |
| --- | --- | --- |
| Startup | Both windows opened with 400 gray dots. The [initial grid](Screenshots/Initial_Grid.png) shows the spacing and margins. | Pass |
| Problem 1 drag | I held the center at (301, 303) and increased the radius from 5 to 150 pixels in steps of 5. The preview edge followed all 30 positions within two pixels. | Pass |
| Problem 1 release | At 150 pixels the program selected 28 dots and reported bounds of 135 and 164 pixels. The [rasterization screenshot](Screenshots/Circle_Rasterization.png) shows a separate example with 17 blue dots, a thick blue circle and two thin red circles. | Pass |
| Problem 1 reset | Starting the next drag cleared the old circles and returned all 400 dots to gray. A one-pixel drag from the center of a dot produced a message explaining why there were no bounds. | Pass |
| Problem 1 resize | In a separate callback check, widening the canvas from 720 to 960 pixels changed the selection from 28 dots to 24. The status updated the outer radius from 164 to 165 pixels and kept the original radius at 150. | Pass |
| Problem 2 selection | Clicking the first dot turned it blue. A click at (0, 0) left it selected. Clicking the dot again turned it gray. | Pass |
| Problem 2 circle | G drew a red circle and kept the selected points blue. Compare the [selection](Screenshots/Selected_Points.png) with the [fitted circle](Screenshots/Best_Fit_Circle.png). | Pass |
| Problem 2 clear | C removed the curve and restored all 400 gray dots. | Pass |
| Problem 2 invalid input | With no points, two points or three points in a line, G displayed a specific explanation. The program continued accepting input. The unit suite also checked a single point. | Pass |
| Extra credit ellipse | E drew a [green ellipse](Screenshots/Best_Fit_Ellipse.png) through the region marked by 20 selected points. The reported semi-axes were 232.9 and 130.6 pixels with a rotation of −29.8°. | Pass |
| Changing a selection | Adding a dot removed the previous fit in both circle and ellipse mode. | Pass |
| Exit | Esc closed each test window with exit code 0. | Pass |
