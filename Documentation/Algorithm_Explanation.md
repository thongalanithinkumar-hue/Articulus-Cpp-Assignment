# Algorithm Explanation

## 1. Shared Foundation: 20 × 20 Grid & Coordinate Mapping

- **Grid layout:** `CoordinateMapper` computes a uniform spacing $s = \min\left(\frac{W(1 - 2m)}{19}, \frac{H(1 - 2m)}{19}\right)$ with margin fraction $m = 0.10$, ensuring circles are geometrically undistorted regardless of window aspect ratio.
- **Coordinate conversion:** Each logical point $(r, c) \in [0, 19]^2$ maps to canvas coordinates:
  $$x = x_0 + c \cdot s, \quad y = y_0 + r \cdot s$$
  where $(x_0, y_0)$ centers the grid in the viewport.
- **Point selection hit-testing:** `GridModel::findNearestPoint` scans all 400 points in $O(400)$ time and accepts a click only if its Euclidean distance to the nearest grid point is $\le 0.42 \cdot s$.


## 2. Problem 1 – Circle Rasterization

### Center & Radius Calculation
- On mouse-down, the exact floating-point pixel coordinates $(x_1, y_1)$ are stored without snapping to the grid.
- During mouse motion (`glutMotionFunc`), the preview radius is continuously updated via Euclidean distance:
  $$r = \sqrt{(x_2 - x_1)^2 + (y_2 - y_1)^2}$$

### Circumference Point Selection Strategy
On mouse-up, `CircleRasterizer::rasterize` evaluates every grid point $p_i$ in $O(400)$ time:
1. Compute its distance from the exact center: $d_i = \|p_i - c\|_2$.
2. Compute the radial error: $e_i = |d_i - r|$.
3. Select $p_i$ if $e_i \le 0.5 \cdot s$, where $s$ is the grid spacing.

The symmetric radial band extends half a grid spacing inside and outside the ideal circumference. It includes both boundaries and may contain several points in one direction or none in another. If the only match is the center dot, the rasterizer clears the selection and keeps the original circle visible. The status message explains why there are no bounding circles. Resizing recalculates both the selection and the displayed radii.

### Inner & Outer Bounding Circles
Over all selected points $S$ (complexity $O(|S|)$):
$$r_{\text{inner}} = \min_{i \in S} d_i, \quad r_{\text{outer}} = \max_{i \in S} d_i$$
Both circles share the original unsnapped center $(x_1, y_1)$ and are rendered as thin red circles (`glLineWidth(1.0f)`), while the original circle is rendered in thick blue (`glLineWidth(3.0f)`). If $r \le \epsilon$ or $S = \emptyset$, the rasterizer returns cleanly without drawing invalid circles.

---

## 3. Problem 2 – Best-Fit Circle

### Centroid-Shifted Algebraic Least Squares (Kasa Method)
Starting from $(x - a)^2 + (y - b)^2 = r^2$, we first deduplicate repeated points and shift all $n$ unique points to their centroid $(\bar{x}, \bar{y})$:
$$u_i = x_i - \bar{x}, \quad v_i = y_i - \bar{y}, \quad z_i = u_i^2 + v_i^2$$

Expanding the circle equation in centered coordinates gives:
$$u_i^2 + v_i^2 + A u_i + B v_i + C = 0$$

Minimizing $\sum_{i=1}^{n} (A u_i + B v_i + C + z_i)^2$ yields the $3 \times 3$ normal equations:
$$\begin{bmatrix} \sum u_i^2 & \sum u_i v_i & \sum u_i \\ \sum u_i v_i & \sum v_i^2 & \sum v_i \\ \sum u_i & \sum v_i & n \end{bmatrix} \begin{bmatrix} A \\ B \\ C \end{bmatrix} = -\begin{bmatrix} \sum u_i z_i \\ \sum v_i z_i \\ \sum z_i \end{bmatrix}$$

### Linear Solver & Parameter Recovery
- The $3 \times 3$ system is solved via **Gaussian elimination with partial pivoting** (`GeometryUtils::solveLinearSystem`), checking pivot magnitudes against a singularity tolerance ($10^{-10}$).
- Center and radius are recovered as:
  $$a = -\frac{A}{2} + \bar{x}, \quad b = -\frac{B}{2} + \bar{y}, \quad r = \sqrt{\frac{A^2 + B^2}{4} - C}$$

### Invalid-Input & Edge-Case Handling
- **0, 1, or 2 distinct points:** Rejected immediately with a clear status message.
- **Non-finite coordinates:** Reject NaN or infinity before deduplication. Validate the final center, radius and RMS error before reporting success.
- **Repeated points:** Deduplicated before counting and fitting.
- **Collinear / nearly collinear points:** Detected both geometrically (scale-aware perpendicular deviation from the widest baseline) and numerically (small pivot, non-positive $r^2$, non-finite output, or excessive radius $> 10^6$).

---

## 4. Extra Credit – Best-Fit Ellipse

`EllipseFitter` implements the **Halir & Flusser (1998)** numerically stable reformulation of the **Fitzgibbon–Pilu–Fisher** direct least-squares ellipse fit with zero external libraries:
1. Validate at least 5 distinct non-collinear points and normalize coordinates by centroid and maximum span.
2. Partition the conic $Au^2 + Buv + Cv^2 + Du + Ev + F = 0$ into quadratic ($D_1 = [u^2, uv, v^2]$) and linear ($D_2 = [u, v, 1]$) blocks to form $3 \times 3$ scatter matrices $S_1, S_2, S_3$.
3. Reduce the $6 \times 6$ generalized eigensystem to a $3 \times 3$ eigensystem $M \mathbf{a}_1 = \lambda \mathbf{a}_1$, where $M = C_1^{-1}(S_1 - S_2 S_3^{-1} S_2^T)$.
4. Solve the characteristic cubic analytically for real eigenvalues, extract nullspace eigenvectors, and select the eigenvector satisfying the ellipse constraint $4AC - B^2 > 0$.
5. Recover center, rotation angle $\theta = \frac{1}{2}\operatorname{atan2}(B, A - C)$, and semi-major / semi-minor axes, then draw the rotated ellipse via a 100-segment OpenGL `GL_LINE_LOOP`.

---

## 5. Complexity Summary

| Operation | Time Complexity |
| :--- | :--- |
| Initialize / render 20 × 20 grid | $O(400)$ |
| Find nearest grid point | $O(400)$ |
| Problem 1 rasterization | $O(400)$ |
| Inner / outer radii calculation | $O(k)$ for $k$ selected points |
| Problem 2 circle fit | $O(n^2)$ overall, including preprocessing, linear accumulation and a fixed-size solve |
| Extra Credit ellipse fit | $O(n^2)$ overall, including preprocessing, linear scatter accumulation and a fixed-size eigensystem |
| OpenGL circle / ellipse draw | $O(72)$ / $O(100)$ vertices |

For $n$ input points, deduplication can compare each point with all earlier distinct points. The collinearity check also scans every pair of distinct points to find the widest baseline. Each step takes $O(n^2)$ time in the worst case and dominates the subsequent fit.
