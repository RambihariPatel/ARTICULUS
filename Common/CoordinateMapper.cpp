#include "CoordinateMapper.h"
#include <algorithm>
#include <cmath>

const double CoordinateMapper::DEFAULT_HIT_RADIUS_GRID = 0.42;

CoordinateMapper::CoordinateMapper(int gridCols, int gridRows)
    : _gridCols(gridCols > 0 ? gridCols : 20)
    , _gridRows(gridRows > 0 ? gridRows : 20)
    , _canvasWidth(500)
    , _canvasHeight(500)
    , _spacing(1.0)
    , _originX(0.0)
    , _originY(0.0)
{
    setCanvasSize(_canvasWidth, _canvasHeight);
}

void CoordinateMapper::setCanvasSize(int canvasWidth, int canvasHeight)
{
    _canvasWidth = canvasWidth > 1 ? canvasWidth : 1;
    _canvasHeight = canvasHeight > 1 ? canvasHeight : 1;

    // Reserve one grid-spacing unit of margin on every side while preserving a 1:1 square lattice.
    const double spacingX = static_cast<double>(_canvasWidth) / static_cast<double>(_gridCols + 1);
    const double spacingY = static_cast<double>(_canvasHeight) / static_cast<double>(_gridRows + 1);
    _spacing = (std::min)(spacingX, spacingY);

    const double totalGridWidth = static_cast<double>(_gridCols - 1) * _spacing;
    const double totalGridHeight = static_cast<double>(_gridRows - 1) * _spacing;

    _originX = (static_cast<double>(_canvasWidth) - totalGridWidth) * 0.5;
    _originY = (static_cast<double>(_canvasHeight) - totalGridHeight) * 0.5;
}

double CoordinateMapper::gridSpacing() const
{
    return _spacing;
}

Geometry::Point2D CoordinateMapper::gridToCanvas(const Geometry::Point2D& gridPoint) const
{
    return Geometry::Point2D(
        _originX + gridPoint.x * _spacing,
        _originY + gridPoint.y * _spacing
    );
}

Geometry::Point2D CoordinateMapper::gridToCanvas(int col, int row) const
{
    return gridToCanvas(Geometry::Point2D(static_cast<double>(col), static_cast<double>(row)));
}

Geometry::Point2D CoordinateMapper::canvasToGrid(double canvasX, double canvasY) const
{
    return Geometry::Point2D(
        (canvasX - _originX) / _spacing,
        (canvasY - _originY) / _spacing
    );
}

double CoordinateMapper::gridDistanceToCanvas(double gridDistance) const
{
    return gridDistance * _spacing;
}

double CoordinateMapper::canvasDistanceToGrid(double canvasDistance) const
{
    return canvasDistance / _spacing;
}

bool CoordinateMapper::hitTestGridPoint(double canvasX, double canvasY,
                                        Geometry::GridCoord& outCoord,
                                        double maxGridDistance) const
{
    // Because the lattice is uniform and orthogonal, the nearest integer lattice point
    // to any continuous point (gx, gy) is found directly in O(1) time via rounding.
    const Geometry::Point2D gridPt = canvasToGrid(canvasX, canvasY);
    const int nearestCol = static_cast<int>(std::floor(gridPt.x + 0.5));
    const int nearestRow = static_cast<int>(std::floor(gridPt.y + 0.5));

    if (nearestCol < 0 || nearestCol >= _gridCols || nearestRow < 0 || nearestRow >= _gridRows) {
        return false;
    }

    const double dx = gridPt.x - static_cast<double>(nearestCol);
    const double dy = gridPt.y - static_cast<double>(nearestRow);
    if ((dx * dx + dy * dy) <= (maxGridDistance * maxGridDistance)) {
        outCoord = Geometry::GridCoord(nearestCol, nearestRow);
        return true;
    }

    return false;
}
