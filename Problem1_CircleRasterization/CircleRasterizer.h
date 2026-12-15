#ifndef CircleRasterizer_h
#define CircleRasterizer_h

#include "GeometryUtils.h"
#include <vector>

//! Result of rasterizing a continuous circle onto a regular integer grid.
struct RasterizationResult
{
    //! Grid lattice coordinates (col, row) that nearest represent the circle circumference.
    std::vector<Geometry::GridCoord> highlightedPoints;

    //! Minimum Euclidean distance (in logical grid units) from the circle center to any highlighted point.
    double innerRadius;

    //! Maximum Euclidean distance (in logical grid units) from the circle center to any highlighted point.
    double outerRadius;

    //! True if at least one grid point was highlighted and inner/outer radii are defined.
    bool hasBounds;

    RasterizationResult()
        : innerRadius(0.0)
        , outerRadius(0.0)
        , hasBounds(false)
    {
    }
};

//! CircleRasterizer implements exact Voronoi-cell nearest-neighbor circle rasterization
//! in logical grid space with O(R) band-scan complexity.
//!
//! Definition of nearest neighbor:
//!   A grid point (col, row) belongs to the rasterized circle if and only if there exists
//!   at least one point q on the continuous circle whose closest integer lattice point is
//!   (col, row). Equivalently, the continuous circle intersects the closed unit Voronoi
//!   square [col - 0.5, col + 0.5] x [row - 0.5, row + 0.5].
class CircleRasterizer
{
public:
    //! Test whether a circle centered at (cx, cy) with radius R intersects the unit
    //! Voronoi square centered at integer lattice coordinate (col, row).
    static bool intersectsVoronoiCell(double cx, double cy, double radius, int col, int row);

    //! Rasterize a circle in logical grid space onto a (gridCols x gridRows) lattice.
    //! Runs in O(R) time by scanning only the horizontal boundary intervals of each row.
    static RasterizationResult rasterize(const Geometry::Point2D& centerGrid,
                                         double radiusGrid,
                                         int gridCols,
                                         int gridRows);
};

#endif // CircleRasterizer_h
