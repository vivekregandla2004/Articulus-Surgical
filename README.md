# Articulus-Surgical

## Circle rasterization and fitting

Two single-window Windows programs share one C++11 geometry module and GLUT
front end. They use Windows OpenGL and classic Win32 GLUT 3.7.6. No additional
graphics or math packages are required. The supplied brief did not include
the VS2013 skeleton, so the window code is standalone.

## Run

For a fresh clone, follow the build steps below first. The build places
glut32.dll beside both executables. Keep these three files together.

| Program | Interaction |
| --- | --- |
| build/bin/raster.exe | Press anywhere inside the white board and drag. Release to see the blue samples, thick blue input circle and thin red bounds. The next press starts over. |
| build/bin/fit.exe | Click a dot to select it. Click again to remove it. G fits a circle, E fits an ellipse to the same selection. Editing the selection hides the previous curve. |

C clears either board. Esc exits. The panel reports distances in grid
intervals from the top-left point (0,0). Positive y and positive angles go
clockwise/down the screen. Curves are clipped at the white board. For best
text readability use the default window size or larger.

Try a circle through (4,9), (9,4), (14,9) and (9,14). G should give center
(9,9), radius 5. For a rotated ellipse try (10,11), (11,10), (8,12), (12,8)
and (7,8), or select a ring of points by eye and compare G and E.

## Build and test on Windows

Use an i686 MinGW-w64 toolchain (tested with WinLibs GCC 16.2) and the
included 32-bit GLUT files. Copy `.env.example` to `.env` on a fresh clone.
Edit MINGW_ROOT in .env if the toolchain lives
elsewhere. Run these commands from the extracted project directory in PowerShell.

~~~powershell
.\project.cmd build
.\project.cmd unit
.\project.cmd test
~~~

The build produces both executables. Unit tests need no display. The test
command rebuilds, checks both GLUT applications with synthetic input in
short-lived windows, then runs the unit tests. A nonzero exit code means
failure. Close running copies before rebuilding. The compiler uses
-std=c++11 -m32 and defines _STDCALL_SUPPORTED so the legacy GLUT header
declares the correct Win32 calling convention.

For this workstation, .\project.cmd opens the isolated VS Code environment
on D. Choose either program in Run and Debug and press F5. Ctrl+Shift+B
builds both. The VS Code compiler, cache and debugger paths under .vscode
are workstation-specific. Command-line builds work independently of VS Code.
The launcher scopes environment changes to its process and its children.

## Design

- src/geometry.cpp contains only numerical operations, independent of OpenGL.
- src/model.h owns selection, drag state, commands and error messages.
- src/main.cpp maps mouse coordinates through the inverse viewport transform,
  draws the board and connects GLUT callbacks. FIT_PROGRAM selects the second
  application at compile time. Only the callback bridge uses shared state.
- tests/unit.cpp exercises ties, clipping, resets, invalid selections, exact
  and noisy circles, rotated ellipses and all 400 points.

### 1. Nearest samples and radial bounds

A point qualifies when it is a nearest lattice node for at least one
position on the continuous circumference. Its region is a closed unit
square centered on the node. The finite board ends half a step beyond the
edge nodes. Equal-distance ties include every touching cell.

For absolute offsets x,y from the unsnapped center to a node, the squared
distance to the closest location in its square is
max(x-0.5,0)^2 + max(y-0.5,0)^2. The farthest is
(x+0.5)^2 + (y+0.5)^2. Distances vary continuously across the square,
so the squared radius must lie between these limits. This avoids gaps from
angular sampling and handles small circles. One pass over 400 cells takes
O(side^2) time and constant working space beyond the marks.

The red radii are the minimum and maximum center-to-node distances among
the highlighted nodes. These are tight concentric bounds on the samples.
Equal bounds overlap, a zero radius degenerates to a point, and a curve
entirely outside the grid has no bounds. A click without dragging clears.

### 2. Least-squares circle

For points centered at their mean, solve the two-variable normal equations
for the algebraic center offset using rows (x,y) and targets (x^2+y^2)/2.
Centering removes the constant term. A singular system means no unique
circle, including collinear selections.

The algebraic estimate seeds a geometric fit minimizing the sum of squared
radial errors. At a fixed center the optimal radius is the mean distance.
Subtract the mean unit direction from each distance derivative to account
for this radius dependence. A damped Gauss-Newton step solves a 2-by-2
system. Only cost-reducing steps are accepted. Increase damping on rejection
and reduce it on success. At most 64 iterations cost O(64 n) time and
constant solver space. This is a local optimization. Very short arcs can
give large radii and nearly straight curves.

### 3. Optional rotated ellipse

Center the selection and normalize by its RMS distance. Fit

    (1+u)x^2 + 2vxy + (1-u)y^2 + dx + ey + f = 0

by least squares with the quadratic trace fixed at two. The objective is
squared algebraic residual, not perpendicular distance. The quadratic
eigenvalues are 1 +/- h, where h = sqrt(u^2+v^2). Constrain h to at most
(20^2-1)/(20^2+1) to keep the form positive definite and cap the semiaxis
ratio at 20:1. If the unconstrained fit violates this limit, penalize
u^2+v^2. Doubling then bisecting the penalty locates the boundary because
the fitted norm decreases as the penalty increases.

Complete the square for the center, then use the eigenvalues and principal
direction to recover both semiaxes and rotation. Undo normalization before
drawing. The solver needs five independent rows. Degenerate selections
prompt the user to change the points. Accumulation costs O(n), followed by
small fixed-size linear solves. As with any algebraic fit, extreme outliers
or points on a short arc may yield a visually poor ellipse.

## Dependencies

The files under dependencies/glut and the runtime copy of glut32.dll are
the original Win32 GLUT distribution by Nate Robins, included separately
from the application sources. See dependencies/glut/README-win32.txt and
https://user.xmission.com/~nate/glut.html for the distribution details.

