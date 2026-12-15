#ifndef GridModel_h
#define GridModel_h

#include "GeometryUtils.h"
#include <vector>

//! GridModel manages the logical state of a 2D regular lattice of points (default 20 x 20).
//! Coordinates are stored strictly in logical grid indices (col in [0, cols-1], row in [0, rows-1]),
//! completely decoupled from pixel/canvas coordinates.
class GridModel
{
public:
    static const int DEFAULT_GRID_SIZE = 20;

    //! Construct a grid model with the specified number of columns and rows.
    explicit GridModel(int cols = DEFAULT_GRID_SIZE, int rows = DEFAULT_GRID_SIZE);

    //! Number of columns in the grid.
    int cols() const;

    //! Number of rows in the grid.
    int rows() const;

    //! Total number of grid points (cols * rows).
    int pointCount() const;

    //! Check whether (col, row) lies within the valid grid bounds.
    bool isValid(int col, int row) const;

    //! Check whether the grid point at (col, row) is currently selected/highlighted.
    bool isSelected(int col, int row) const;

    //! Set the selection state of a specific grid point.
    void setSelected(int col, int row, bool selected);

    //! Toggle the selection state of a specific grid point.
    //! \return The new selection state after toggling (false if out of bounds).
    bool toggleSelected(int col, int row);

    //! Clear all selections (resetting every point to unselected/gray).
    void clearSelection();

    //! Highlight all coordinates in the given list (does not clear prior selections automatically).
    void selectPoints(const std::vector<Geometry::GridCoord>& coords);

    //! Return the count of currently selected points.
    int selectedCount() const;

    //! Collect all currently selected points in logical grid coordinates (x = col, y = row).
    std::vector<Geometry::Point2D> getSelectedPoints() const;

private:
    int index(int col, int row) const;

private:
    int _cols;
    int _rows;
    std::vector<bool> _selected;
};

#endif // GridModel_h
