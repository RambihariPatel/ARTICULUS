#ifndef CoordinateMapper_h
#define CoordinateMapper_h

#include "GeometryUtils.h"

//! CoordinateMapper transforms coordinates between:
//!   1. Canvas (pixel) space: origin at top-left (0, 0), X right, Y down.
//!   2. Logical grid space: continuous R^2 where grid lattice points lie at exact integer
//!      coordinates (col, row) for col in [0, gridCols-1], row in [0, gridRows-1].
//!
//! Uniform aspect-ratio-preserving spacing ensures circles in grid space remain exact
//! circles in canvas space even when the user resizes the window to a non-square aspect ratio.
class CoordinateMapper
{
public:
    //! Default click-selection tolerance in grid-spacing units (0.45 leaves a small gap
    //! between adjacent cells so clicks far from a dot do not accidentally toggle a point).
    static const double DEFAULT_HIT_RADIUS_GRID;

    //! Construct a coordinate mapper for a grid of the given dimensions.
    explicit CoordinateMapper(int gridCols = 20, int gridRows = 20);

    //! Update mapping parameters when the canvas dimensions change.
    void setCanvasSize(int canvasWidth, int canvasHeight);

    //! Spacing between adjacent grid points in pixels.
    double gridSpacing() const;

    //! Convert a continuous logical grid point to canvas pixel coordinates.
    Geometry::Point2D gridToCanvas(const Geometry::Point2D& gridPoint) const;

    //! Convert an integer grid lattice index (col, row) to canvas pixel coordinates.
    Geometry::Point2D gridToCanvas(int col, int row) const;

    //! Convert canvas pixel coordinates to continuous (unsnapped) logical grid coordinates.
    Geometry::Point2D canvasToGrid(double canvasX, double canvasY) const;

    //! Scale a distance/radius from logical grid units to canvas pixels.
    double gridDistanceToCanvas(double gridDistance) const;

    //! Scale a distance/radius from canvas pixels to logical grid units.
    double canvasDistanceToGrid(double canvasDistance) const;

    //! Find the nearest grid point to a canvas mouse click in O(1) time.
    //! \param canvasX           Mouse X coordinate in pixels.
    //! \param canvasY           Mouse Y coordinate in pixels.
    //! \param outCoord          Output integer (col, row) of the hit grid point.
    //! \param maxGridDistance   Maximum allowed Euclidean distance in grid units.
    //! \return true if the click falls within maxGridDistance of a valid grid point.
    bool hitTestGridPoint(double canvasX, double canvasY,
                          Geometry::GridCoord& outCoord,
                          double maxGridDistance = DEFAULT_HIT_RADIUS_GRID) const;

private:
    int _gridCols;
    int _gridRows;
    int _canvasWidth;
    int _canvasHeight;
    double _spacing;
    double _originX;
    double _originY;
};

#endif // CoordinateMapper_h
