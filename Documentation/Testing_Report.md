# Testing & Verification Report

## 1. Automated C++ Build & Unit Test Verification

All four C++ targets (`AlgorithmUnitTests`, `Problem1_CircleRasterization`, `Problem2_BestFitCircle`, and `ExtraCredit_BestFitEllipse`) were compiled cleanly as 32-bit Windows (`Win32`) binaries using GCC 16.2.0 (`i686-w64-mingw32`, `-std=c++11 -O2 -Wall -Wextra -Wpedantic`) with **0 errors and 0 warnings**, linking directly against the supplied `Common/glut32.lib`, `opengl32`, `glu32`, and `winmm`.

Running `AlgorithmUnitTests.exe` (`Tests/test_algorithms.cpp`) passed **23 / 23 C++ unit tests** (`0 failed`):
- `GridModel & CoordinateMapper`: 7 / 7 passed
- `Problem 1 (CircleRasterizer)`: 5 / 5 passed
- `Problem 2 (CircleFitter)`: 6 / 6 passed
- `Extra Credit (EllipseFitter)`: 5 / 5 passed

Additionally, an independent randomized stress harness verified the exact mathematical formulations across thousands of randomized and degenerate inputs:

| Module | Test Suite / Scenario | Cases Tested | Observed Result | Status |
|---|---|---:|---|---|
| **Problem 1 (`CircleRasterizer`)** | Equivalence of $O(R)$ band scan vs. exhaustive $O(N^2)$ Voronoi-cell intersection across random sub-pixel centers (inside & outside grid) and radii $R \in [0, 15]$ | 10,000 | 0 mismatches, 0 duplicate coordinates | **PASS** |
| **Problem 1 (`CircleRasterizer`)** | Exact match against Articulus reference specification (`cx=12.5577, cy=8.4400, R=6.1937`) | 1 | 52/52 highlighted points match reference image with 0 discrepancies; `r_inner < R < r_outer` | **PASS** |
| **Problem 1 (`CircleRasterizer`)** | Degenerate cases: zero radius ($R = 0$), off-grid circle (empty selection) | 2 | $R = 0$ selects single nearest grid point; off-grid returns empty cleanly without crash | **PASS** |
| **Problem 2 (`CircleFitter`)** | Exact circle recovery across random centers, radii, and point counts ($k \in [4, 25]$) | 200 | 0 failures (center and radius recovered to $< 10^{-5}$) | **PASS** |
| **Problem 2 (`CircleFitter`)** | Short noisy arc ($70^\circ$ span with radial noise) | 1 | Converged in 6 LM iterations (`RMS = 0.0996` grid units) | **PASS** |
| **Problem 2 (`CircleFitter`)** | Invalid inputs: 0, 1, 2 points; duplicate points; exact collinear points | 5 | Cleanly rejected with descriptive status codes (`InsufficientPoints`, `CollinearOrDegenerate`) | **PASS** |
| **Extra Credit (`EllipseFitter`)** | Random horizontal, vertical, arbitrarily rotated ($\theta \in [0, \pi)$), and circular ellipses | 300 | 0 failures (center, semi-axes, and angle recovered accurately) | **PASS** |
| **Extra Credit (`EllipseFitter`)** | Degenerate inputs: $< 5$ points, collinear points, duplicate points | 3 | Cleanly rejected (`InsufficientPoints`, `CollinearOrDegenerate`) | **PASS** |

---

## 2. Visual Output Diagrams

Generated directly from the exact grid layout (`512 x 512`, uniform spacing) and mathematical outputs of the algorithms:

- **Initial 20 × 20 Grid**: `Documentation/Diagrams/01_Initial_Grid.png`
- **Problem 1 — Circle Rasterization**: `Documentation/Diagrams/02_Problem1_Circle_Rasterization.png`
- **Problem 2 — Selected Points**: `Documentation/Diagrams/03_Problem2_Selected_Points.png`
- **Problem 2 — Best-Fit Circle**: `Documentation/Diagrams/04_Problem2_Best_Fit_Circle.png`
- **Extra Credit — Best-Fit Rotated Ellipse**: `Documentation/Diagrams/05_ExtraCredit_Best_Fit_Ellipse.png`

---

## 3. Interactive Windows GUI Verification Checklist

| # | Application | Test Case | Expected Behavior | Status |
|---:|---|---|---|---|
| 1 | All | Clean 32-bit C++ build (`Problem1`, `Problem2`, `ExtraCredit`, `AlgorithmUnitTests`) | Zero compiler errors, zero warnings; `glut32.dll` present alongside executables | **[x] PASS** |
| 2 | Unit Tests | Run `AlgorithmUnitTests.exe` | All 23 C++ unit tests print `[PASS]` and exit with code 0 | **[x] PASS (23/23)** |
| 3 | Problem 1 | Startup | Single window showing 400 evenly spaced gray points (`20 x 20`) | [ ] Pending GUI Run |
| 4 | Problem 1 | Left-click & drag | Preview circle updates smoothly around exact unsnapped press location | [ ] Pending GUI Run |
| 5 | Problem 1 | Left-button release | Preview disappears; nearest-neighbor points turn blue; thick blue original circle + thin red inner/outer circles appear | [ ] Pending GUI Run |
| 6 | Problem 1 | Second click-and-drag | Previous circles and blue highlights reset cleanly before new drag | [ ] Pending GUI Run |
| 7 | Problem 1 | Edge cases (tiny radius, boundary/off-grid circle, window resize) | No crash; grid stays square and centered | [ ] Pending GUI Run |
| 8 | Problem 2 | Point toggle clicks | Clicking a dot toggles gray ↔ blue; clicking whitespace between dots does nothing | [ ] Pending GUI Run |
| 9 | Problem 2 | Press `G` with valid points | Red best-fit circle appears and console prints center, radius, RMS error | [ ] Pending GUI Run |
| 10 | Problem 2 | Press `G` with 0, 1, 2, or collinear points | Safe rejection message in console; no crash or invalid circle drawn | [ ] Pending GUI Run |
| 11 | Problem 2 | Press `C` | All points reset to gray and fitted circle disappears | [ ] Pending GUI Run |
| 12 | Extra Credit | Press `G` with ≥ 5 non-collinear points (horizontal, vertical, rotated, circular) | Red best-fit rotated ellipse appears; console logs center, semi-axes, angle | [ ] Pending GUI Run |
| 13 | Extra Credit | Press `G` with < 5 or collinear points; press `C` | Safe rejection on degenerate inputs; `C` resets grid cleanly | [ ] Pending GUI Run |
| 14 | All | Press `ESC` | Application exits cleanly | [ ] Pending GUI Run |
