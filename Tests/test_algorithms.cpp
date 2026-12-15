#include "CoordinateMapper.h"
#include "GeometryUtils.h"
#include "GridModel.h"
#include "CircleRasterizer.h"
#include "CircleFitter.h"
#include "EllipseFitter.h"

#include <cmath>
#include <iostream>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace
{
    int g_passed = 0;
    int g_failed = 0;

    void check(bool condition, const std::string& name)
    {
        if (condition) {
            ++g_passed;
            std::cout << "  [PASS] " << name << std::endl;
        } else {
            ++g_failed;
            std::cout << "  [FAIL] " << name << std::endl;
        }
    }

    bool nearEqual(double a, double b, double tol)
    {
        return std::fabs(a - b) <= tol;
    }

    // Normalize ellipse angle modulo PI into [0, PI) for comparison.
    double normalizeAngleModPi(double rad)
    {
        double a = std::fmod(rad, Geometry::PI);
        if (a < 0.0) {
            a += Geometry::PI;
        }
        return a;
    }

    double angularDiffModPi(double a, double b)
    {
        const double na = normalizeAngleModPi(a);
        const double nb = normalizeAngleModPi(b);
        double d = std::fabs(na - nb);
        if (d > 0.5 * Geometry::PI) {
            d = Geometry::PI - d;
        }
        return d;
    }

    void testGridAndMapper()
    {
        std::cout << "\n--- Testing GridModel & CoordinateMapper ---" << std::endl;
        GridModel grid(20, 20);
        check(grid.pointCount() == 400, "20x20 grid has 400 points");
        check(grid.selectedCount() == 0, "All points start unselected");

        grid.toggleSelected(5, 7);
        check(grid.isSelected(5, 7) && grid.selectedCount() == 1, "Toggle selects point");
        grid.toggleSelected(5, 7);
        check(!grid.isSelected(5, 7) && grid.selectedCount() == 0, "Second toggle deselects point");

        CoordinateMapper mapper(20, 20);
        mapper.setCanvasSize(512, 512);
        const Geometry::Point2D pCanvas = mapper.gridToCanvas(Geometry::Point2D(12.35, 7.82));
        const Geometry::Point2D pBack = mapper.canvasToGrid(pCanvas.x, pCanvas.y);
        check(nearEqual(pBack.x, 12.35, 1e-9) && nearEqual(pBack.y, 7.82, 1e-9),
              "Canvas <-> Grid round-trip preserves fractional coordinates");

        Geometry::GridCoord hit;
        const Geometry::Point2D dotCanvas = mapper.gridToCanvas(10, 14);
        check(mapper.hitTestGridPoint(dotCanvas.x + 2.0, dotCanvas.y - 2.0, hit) &&
              hit.col == 10 && hit.row == 14,
              "O(1) hitTest detects click near grid point");
        check(!mapper.hitTestGridPoint(dotCanvas.x + 0.5 * mapper.gridSpacing(),
                                       dotCanvas.y + 0.5 * mapper.gridSpacing(), hit),
              "O(1) hitTest rejects click midway between grid points");
    }

    void testCircleRasterizer()
    {
        std::cout << "\n--- Testing Problem 1: CircleRasterizer ---" << std::endl;

        // 1. Exact equivalence between O(R) band scan and brute-force O(N^2) Voronoi test
        bool allMatch = true;
        const Geometry::Point2D centers[4] = {
            Geometry::Point2D(12.5577, 8.4400),
            Geometry::Point2D(0.0, 0.0),
            Geometry::Point2D(9.5, 9.5),
            Geometry::Point2D(-1.2, 10.3)
        };
        const double radii[4] = { 6.1937, 0.0, 3.25, 8.7 };

        for (int t = 0; t < 4; ++t) {
            const RasterizationResult fast = CircleRasterizer::rasterize(centers[t], radii[t], 20, 20);
            std::set<std::pair<int, int> > fastSet;
            for (std::size_t i = 0; i < fast.highlightedPoints.size(); ++i) {
                fastSet.insert(std::make_pair(fast.highlightedPoints[i].col, fast.highlightedPoints[i].row));
            }
            std::set<std::pair<int, int> > bruteSet;
            for (int r = 0; r < 20; ++r) {
                for (int c = 0; c < 20; ++c) {
                    if (CircleRasterizer::intersectsVoronoiCell(centers[t].x, centers[t].y, radii[t], c, r)) {
                        bruteSet.insert(std::make_pair(c, r));
                    }
                }
            }
            if (fastSet != bruteSet) {
                allMatch = false;
            }
        }
        check(allMatch, "O(R) band scan matches brute-force Voronoi intersection on all test circles");

        // 2. Reference circle check (matches Articulus reference image: 52 points)
        const RasterizationResult refRes =
            CircleRasterizer::rasterize(Geometry::Point2D(12.5577, 8.4400), 6.1937, 20, 20);
        check(refRes.highlightedPoints.size() == 52, "Reference circle selects 52 nearest-neighbor grid points");
        check(refRes.hasBounds && refRes.innerRadius < 6.1937 && refRes.outerRadius > 6.1937,
              "Inner radius < R < Outer radius for rasterized circle");

        // 3. Zero-radius and off-grid edge cases
        const RasterizationResult zeroRes =
            CircleRasterizer::rasterize(Geometry::Point2D(5.2, 7.1), 0.0, 20, 20);
        check(zeroRes.highlightedPoints.size() == 1 &&
              zeroRes.highlightedPoints[0].col == 5 &&
              zeroRes.highlightedPoints[0].row == 7,
              "Zero-radius circle selects single nearest grid point without crash");

        const RasterizationResult emptyRes =
            CircleRasterizer::rasterize(Geometry::Point2D(-10.0, -10.0), 2.0, 20, 20);
        check(emptyRes.highlightedPoints.empty() && !emptyRes.hasBounds,
              "Off-grid circle returns empty result safely");
    }

    void testCircleFitter()
    {
        std::cout << "\n--- Testing Problem 2: CircleFitter ---" << std::endl;

        // 1. Exact points on a circle
        std::vector<Geometry::Point2D> exactPts;
        for (int i = 0; i < 12; ++i) {
            const double ang = (2.0 * Geometry::PI * i) / 12.0;
            exactPts.push_back(Geometry::Point2D(9.4 + 5.7 * std::cos(ang), 10.8 + 5.7 * std::sin(ang)));
        }
        const CircleFitResult exactRes = CircleFitter::fit(exactPts);
        check(exactRes.succeeded() &&
              nearEqual(exactRes.circle.center.x, 9.4, 1e-6) &&
              nearEqual(exactRes.circle.center.y, 10.8, 1e-6) &&
              nearEqual(exactRes.circle.radius, 5.7, 1e-6) &&
              exactRes.rmsError < 1e-6,
              "Recovers exact circle center and radius to <1e-6");

        // 2. Short noisy arc (LM refinement accuracy)
        std::vector<Geometry::Point2D> arcPts;
        const double offsets[7] = { 0.08, -0.05, 0.04, -0.07, 0.06, -0.04, 0.02 };
        for (int i = 0; i < 7; ++i) {
            const double ang = -0.7 + (1.4 * i) / 6.0;
            const double r = 6.5 + offsets[i];
            arcPts.push_back(Geometry::Point2D(8.0 + r * std::cos(ang), 9.0 + r * std::sin(ang)));
        }
        const CircleFitResult arcRes = CircleFitter::fit(arcPts);
        check(arcRes.succeeded() && arcRes.rmsError < 0.1,
              "Fits noisy short arc accurately with Levenberg-Marquardt refinement");

        // 3. Invalid inputs
        std::vector<Geometry::Point2D> emptyPts;
        check(!CircleFitter::fit(emptyPts).succeeded(), "Rejects 0 points");

        std::vector<Geometry::Point2D> twoPts;
        twoPts.push_back(Geometry::Point2D(1.0, 2.0));
        twoPts.push_back(Geometry::Point2D(5.0, 6.0));
        check(CircleFitter::fit(twoPts).status == CircleFitStatus::InsufficientPoints,
              "Rejects 2 points as InsufficientPoints");

        std::vector<Geometry::Point2D> collinearPts;
        for (int i = 0; i < 5; ++i) {
            collinearPts.push_back(Geometry::Point2D(2.0 + i, 3.0 + 2.0 * i));
        }
        check(CircleFitter::fit(collinearPts).status == CircleFitStatus::CollinearOrDegenerate,
              "Rejects collinear points cleanly");

        std::vector<Geometry::Point2D> duplicatePts;
        duplicatePts.push_back(Geometry::Point2D(4.0, 4.0));
        duplicatePts.push_back(Geometry::Point2D(4.0, 4.0));
        duplicatePts.push_back(Geometry::Point2D(8.0, 4.0));
        check(CircleFitter::fit(duplicatePts).status == CircleFitStatus::InsufficientPoints,
              "Deduplicates repeated points and detects insufficient distinct points");
    }

    void testEllipseFitter()
    {
        std::cout << "\n--- Testing Extra Credit: EllipseFitter ---" << std::endl;

        // 1. Horizontal ellipse
        std::vector<Geometry::Point2D> horizPts;
        for (int i = 0; i < 16; ++i) {
            const double t = (2.0 * Geometry::PI * i) / 16.0;
            horizPts.push_back(Geometry::Point2D(10.0 + 6.0 * std::cos(t), 9.0 + 3.0 * std::sin(t)));
        }
        const EllipseFitResult hRes = EllipseFitter::fit(horizPts);
        check(hRes.succeeded() &&
              nearEqual(hRes.ellipse.center.x, 10.0, 1e-5) &&
              nearEqual(hRes.ellipse.center.y, 9.0, 1e-5) &&
              nearEqual(hRes.ellipse.semiMajor, 6.0, 1e-5) &&
              nearEqual(hRes.ellipse.semiMinor, 3.0, 1e-5) &&
              angularDiffModPi(hRes.ellipse.angleRadians, 0.0) < 1e-5,
              "Recovers horizontal ellipse parameters");

        // 2. Rotated ellipse (37 degrees)
        const double trueAngle = 37.0 * Geometry::PI / 180.0;
        const double cT = std::cos(trueAngle);
        const double sT = std::sin(trueAngle);
        std::vector<Geometry::Point2D> rotPts;
        for (int i = 0; i < 18; ++i) {
            const double t = (2.0 * Geometry::PI * i) / 18.0;
            const double lx = 7.2 * std::cos(t);
            const double ly = 2.8 * std::sin(t);
            rotPts.push_back(Geometry::Point2D(8.5 + lx * cT - ly * sT, 11.2 + lx * sT + ly * cT));
        }
        const EllipseFitResult rRes = EllipseFitter::fit(rotPts);
        check(rRes.succeeded() &&
              nearEqual(rRes.ellipse.center.x, 8.5, 1e-5) &&
              nearEqual(rRes.ellipse.center.y, 11.2, 1e-5) &&
              nearEqual(rRes.ellipse.semiMajor, 7.2, 1e-5) &&
              nearEqual(rRes.ellipse.semiMinor, 2.8, 1e-5) &&
              angularDiffModPi(rRes.ellipse.angleRadians, trueAngle) < 1e-5,
              "Recovers rotated ellipse (37 deg) center, semi-axes, and angle");

        // 3. Circular point set (a == b case)
        std::vector<Geometry::Point2D> circPts;
        for (int i = 0; i < 12; ++i) {
            const double t = (2.0 * Geometry::PI * i) / 12.0;
            circPts.push_back(Geometry::Point2D(9.0 + 4.5 * std::cos(t), 9.0 + 4.5 * std::sin(t)));
        }
        const EllipseFitResult cRes = EllipseFitter::fit(circPts);
        check(cRes.succeeded() &&
              nearEqual(cRes.ellipse.semiMajor, 4.5, 1e-5) &&
              nearEqual(cRes.ellipse.semiMinor, 4.5, 1e-5),
              "Handles circular point sets cleanly");

        // 4. Degenerate inputs (< 5 points and collinear points)
        std::vector<Geometry::Point2D> fourPts(rotPts.begin(), rotPts.begin() + 4);
        check(EllipseFitter::fit(fourPts).status == EllipseFitStatus::InsufficientPoints,
              "Rejects 4 points as InsufficientPoints");

        std::vector<Geometry::Point2D> linePts;
        for (int i = 0; i < 7; ++i) {
            linePts.push_back(Geometry::Point2D(1.0 + i, 1.0 + i));
        }
        check(EllipseFitter::fit(linePts).status == EllipseFitStatus::CollinearOrDegenerate,
              "Rejects 7 collinear points cleanly");
    }
}

int main()
{
    std::cout << "========================================" << std::endl;
    std::cout << " Articulus C++ Assignment - Unit Tests  " << std::endl;
    std::cout << "========================================" << std::endl;

    testGridAndMapper();
    testCircleRasterizer();
    testCircleFitter();
    testEllipseFitter();

    std::cout << "\nSummary: " << g_passed << " passed, " << g_failed << " failed." << std::endl;
    return (g_failed == 0) ? 0 : 1;
}
