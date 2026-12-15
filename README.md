# Articulus — Software Engineer (C++) Assignment

Original C++11 / OpenGL / GLUT solutions for all three parts of the Articulus Software Engineer coding challenge, implemented with **zero third-party libraries** (only the Standard C++ Library and the provided OpenGL/GLU/GLUT starter dependencies):

1. **Problem 1 — Circle Rasterization (`Problem1_CircleRasterization`)**: Exact Voronoi-cell nearest-neighbor circle rasterization in $O(R)$ time, with live click-and-drag preview and inner/outer bounding circles.
2. **Problem 2 — Best-Fit Circle (`Problem2_BestFitCircle`)**: Two-stage geometric least-squares circle fitting (centroid-centered Kåsa algebraic initialization + Levenberg-Marquardt damped Gauss-Newton orthogonal refinement).
3. **Extra Credit — Best-Fit Ellipse (`ExtraCredit_BestFitEllipse`)**: Numerically stable Halíř–Flusser (1998) direct least-squares constrained ellipse fitting with exact rotated ellipse rendering.
4. **Automated Unit Tests (`Tests`)**: Standalone C++ test executable (`AlgorithmUnitTests`) covering all geometric, numerical, and degenerate edge cases without requiring an OpenGL context.

---

## Project Architecture

```text
Articulus_Cpp_Assignment/
├── Articulus_Cpp_Assignment.sln            # Master Visual Studio solution (all 4 projects)
├── CMakeLists.txt                          # Optional cross-platform CMake build
├── README.md
├── Common/                                 # Shared framework, grid, coordinate mapping & math
│   ├── Canvas.h / Canvas.cpp               # Extended GLUT/OpenGL canvas (+mouse motion, thick/thin circles, ellipses)
│   ├── GridModel.h / GridModel.cpp         # Logical 20x20 grid state (decoupled from pixels)
│   ├── CoordinateMapper.h / .cpp           # Aspect-ratio-preserving Canvas <-> Grid transforms & O(1) hit-testing
│   ├── GeometryUtils.h / .cpp              # Point2D, Palette, 2x2/3x3 solvers, 3x3 inverse, cubic root & nullspace solvers
│   ├── glut.h / glut32.lib / glut32.dll    # Supplied Win32 GLUT 3.7 dependency
├── Problem1_CircleRasterization/
│   ├── Problem1_CircleRasterization.sln / .vcxproj / .vcxproj.filters
│   ├── main.cpp, MyCanvas.h / .cpp
│   ├── CircleRasterizer.h / .cpp           # O(R) Voronoi-cell band-scan rasterizer
│   └── glut32.dll
├── Problem2_BestFitCircle/
│   ├── Problem2_BestFitCircle.sln / .vcxproj / .vcxproj.filters
│   ├── main.cpp, MyCanvas.h / .cpp
│   ├── CircleFitter.h / .cpp               # Centered Kasa + Levenberg-Marquardt geometric circle fitter
│   └── glut32.dll
├── ExtraCredit_BestFitEllipse/
│   ├── ExtraCredit_BestFitEllipse.sln / .vcxproj / .vcxproj.filters
│   ├── main.cpp, MyCanvas.h / .cpp
│   ├── EllipseFitter.h / .cpp              # Halir-Flusser direct least-squares ellipse fitter
│   └── glut32.dll
├── Tests/
│   ├── AlgorithmUnitTests.vcxproj
│   └── test_algorithms.cpp                 # Headless C++ unit tests for all modules
└── Documentation/
    ├── Algorithm_Explanation.md            # Full mathematical derivations & complexity analysis
    ├── Testing_Report.md                   # Verification results & interactive test checklist
    └── Diagrams/                           # Algorithmic output visualizations
```

### Key Design Decisions
- **Strict Canvas vs. Logical Grid Separation**: `GridModel` stores only logical indices `(col, row) ∈ {0..19}²`; all rasterization and curve fitting execute in continuous logical grid space $\mathbb{R}^2$. `CoordinateMapper` transforms between logical grid space and pixel space dynamically on resize while preserving a 1:1 square aspect ratio.
- **No Global Application State**: All interactive state is encapsulated inside each project's `MyCanvas` instance; colors and pen widths are centralized in `Geometry::Palette` and class constants.
- **Non-Breaking Extension of `Canvas`**: Preserves the original starter `Canvas` interface while adding `onMouseMotion` (`glutMotionFunc`), floating-point `drawPointF`/`drawCircleF` with automatic OpenGL line-width restoration, and parametric rotated `drawEllipseF`.

---

## Development Environment & Dependencies

- **Target Platform**: Windows (Win32 / x86 to match the supplied 32-bit `glut32.lib` and `glut32.dll`).
- **Compiler / IDE**: Visual Studio 2013 (`v120`, matching the starter project) or any newer Visual Studio (2015, 2017, 2019, 2022) with the **Desktop development with C++** workload.
- **Dependencies**: Standard C++11 library + OpenGL (`opengl32.lib`), GLU (`glu32.lib`), WinMM (`winmm.lib`), and the supplied `Common/glut.h`, `Common/glut32.lib`, `Common/glut32.dll`.

---

## Build & Run Instructions

### Option A: Visual Studio (Recommended on Windows)
1. Open `Articulus_Cpp_Assignment.sln` in Visual Studio (or open any individual problem's `.sln` file).
2. If prompted in Visual Studio 2017/2019/2022 to retarget the platform toolset (`v120` → your installed toolset, e.g. `v143`) and Windows SDK, click **OK**.
3. Ensure the solution platform is set to **`Win32`** (required to link against the supplied 32-bit `glut32.lib`) and configuration to **`Debug`** or **`Release`**.
4. Build the solution (`Ctrl+Shift+B`). A post-build step automatically copies `Common\glut32.dll` to the output directory.
5. Right-click the desired project (`Problem1_CircleRasterization`, `Problem2_BestFitCircle`, `ExtraCredit_BestFitEllipse`, or `AlgorithmUnitTests`) → **Set as Startup Project**, then press **`F5`** (or `Ctrl+F5`) to run.

### Option B: CMake (Windows Win32 or Linux/macOS with FreeGLUT)
```bash
# On Windows (32-bit MSVC generator):
cmake -S . -B build -A Win32
cmake --build build --config Release

# On Linux (requires freeglut3-dev / mesa-common-dev):
cmake -S . -B build
cmake --build build
./build/AlgorithmUnitTests
```

---

## Application Controls

### Problem 1 — Circle Rasterization
| Input | Action |
|---|---|
| **Left-click & drag** | Resets previous result, sets exact unsnapped circle center on press, and updates live preview radius while dragging |
| **Release left button** | Erases preview, highlights nearest-neighbor grid points in blue, draws original circle (thick blue) and inner/outer bounding circles (thin red) |
| **`C`** | Clear canvas and return all 400 grid points to gray |
| **`ESC`** | Exit application |

### Problem 2 — Best-Fit Circle
| Input | Action |
|---|---|
| **Left-click near a grid point** | Toggles that grid point between gray (unselected) and blue (selected) |
| **`G`** | Computes and renders the geometric least-squares best-fit circle (prints center, radius, RMS error to console) |
| **`C`** | Clears all selected points and removes the fitted circle |
| **`ESC`** | Exit application |

### Extra Credit — Best-Fit Ellipse
| Input | Action |
|---|---|
| **Left-click near a grid point** | Toggles that grid point between gray (unselected) and blue (selected) |
| **`G`** | Computes and renders the direct least-squares best-fit rotated ellipse (requires ≥ 5 non-collinear points; prints center, semi-axes, angle, RMS Sampson error to console) |
| **`C`** | Clears all selected points and removes the fitted ellipse |
| **`ESC`** | Exit application |

---

## Documentation
- Detailed mathematical derivations, edge-case analysis, and complexity tables: [`Documentation/Algorithm_Explanation.md`](Documentation/Algorithm_Explanation.md)
- Verification summary and interactive testing report: [`Documentation/Testing_Report.md`](Documentation/Testing_Report.md)
