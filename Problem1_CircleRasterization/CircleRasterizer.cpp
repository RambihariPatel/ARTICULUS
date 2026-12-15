#include "CircleRasterizer.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
    const double HALF_CELL = 0.5;
    const double INTERSECTION_EPS = 1e-9;
}

bool CircleRasterizer::intersectsVoronoiCell(double cx, double cy, double radius, int col, int row)
{
    if (radius < 0.0 || !Geometry::isFinite(cx) || !Geometry::isFinite(cy) || !Geometry::isFinite(radius)) {
        return false;
    }

    // Because the Voronoi cell [col - 0.5, col + 0.5] x [row - 0.5, row + 0.5] is a compact,
    // connected, axis-aligned square, the squared distance function from (cx, cy) attains every
    // value between its minimum dMinSq and maximum dMaxSq on the square (Intermediate Value Theorem).
    // Hence the circle intersects the cell iff dMinSq <= R^2 <= dMaxSq.
    const double absDx = std::fabs(cx - static_cast<double>(col));
    const double absDy = std::fabs(cy - static_cast<double>(row));

    const double dxMin = (absDx > HALF_CELL) ? (absDx - HALF_CELL) : 0.0;
    const double dyMin = (absDy > HALF_CELL) ? (absDy - HALF_CELL) : 0.0;
    const double dxMax = absDx + HALF_CELL;
    const double dyMax = absDy + HALF_CELL;

    const double dMinSq = dxMin * dxMin + dyMin * dyMin;
    const double dMaxSq = dxMax * dxMax + dyMax * dyMax;
    const double radiusSq = radius * radius;
    const double tol = INTERSECTION_EPS * (1.0 + radiusSq);

    return (dMinSq <= radiusSq + tol) && (radiusSq <= dMaxSq + tol);
}

RasterizationResult CircleRasterizer::rasterize(const Geometry::Point2D& centerGrid,
                                                double radiusGrid,
                                                int gridCols,
                                                int gridRows)
{
    RasterizationResult result;

    if (gridCols <= 0 || gridRows <= 0 ||
        radiusGrid < 0.0 ||
        !Geometry::isFinite(centerGrid.x) ||
        !Geometry::isFinite(centerGrid.y) ||
        !Geometry::isFinite(radiusGrid)) {
        return result;
    }

    const double cx = centerGrid.x;
    const double cy = centerGrid.y;
    const double radiusSq = radiusGrid * radiusGrid;

    // Restrict vertical scan to rows whose Voronoi strip can intersect the circle.
    const int rowMin = (std::max)(0, static_cast<int>(std::floor(cy - radiusGrid - HALF_CELL)));
    const int rowMax = (std::min)(gridRows - 1, static_cast<int>(std::ceil(cy + radiusGrid + HALF_CELL)));

    if (rowMin > rowMax) {
        return result;
    }

    double minDistSq = (std::numeric_limits<double>::max)();
    double maxDistSq = 0.0;

    for (int row = rowMin; row <= rowMax; ++row) {
        const double absDy = std::fabs(cy - static_cast<double>(row));
        const double dyMin = (absDy > HALF_CELL) ? (absDy - HALF_CELL) : 0.0;
        const double dyMax = absDy + HALF_CELL;

        const double outerRemSq = radiusSq - dyMin * dyMin;
        if (outerRemSq < -INTERSECTION_EPS * (1.0 + radiusSq)) {
            continue;
        }

        const double dxOuter = std::sqrt((std::max)(0.0, outerRemSq)) + HALF_CELL;
        const int colMin = (std::max)(0, static_cast<int>(std::floor(cx - dxOuter)));
        const int colMax = (std::min)(gridCols - 1, static_cast<int>(std::ceil(cx + dxOuter)));

        if (colMin > colMax) {
            continue;
        }

        // Determine whether this row contains a hollow interior gap that can be skipped in O(1),
        // keeping the total number of cells visited strictly O(R) instead of O(R^2).
        int spanCount = 1;
        int spans[2][2];
        spans[0][0] = colMin;
        spans[0][1] = colMax;

        const double innerRemSq = radiusSq - dyMax * dyMax;
        if (innerRemSq > 0.0) {
            const double dxInner = std::sqrt(innerRemSq) - HALF_CELL;
            if (dxInner > 0.0) {
                const int leftEnd = (std::min)(colMax, static_cast<int>(std::ceil(cx - dxInner)));
                const int rightStart = (std::max)(colMin, static_cast<int>(std::floor(cx + dxInner)));
                if (leftEnd + 1 < rightStart) {
                    spanCount = 2;
                    spans[0][0] = colMin;
                    spans[0][1] = leftEnd;
                    spans[1][0] = rightStart;
                    spans[1][1] = colMax;
                }
            }
        }

        for (int s = 0; s < spanCount; ++s) {
            for (int col = spans[s][0]; col <= spans[s][1]; ++col) {
                if (intersectsVoronoiCell(cx, cy, radiusGrid, col, row)) {
                    result.highlightedPoints.push_back(Geometry::GridCoord(col, row));

                    const double dx = static_cast<double>(col) - cx;
                    const double dy = static_cast<double>(row) - cy;
                    const double distSq = dx * dx + dy * dy;

                    if (distSq < minDistSq) {
                        minDistSq = distSq;
                    }
                    if (distSq > maxDistSq) {
                        maxDistSq = distSq;
                    }
                }
            }
        }
    }

    if (!result.highlightedPoints.empty()) {
        result.innerRadius = std::sqrt(minDistSq);
        result.outerRadius = std::sqrt(maxDistSq);
        result.hasBounds = true;
    }

    return result;
}
