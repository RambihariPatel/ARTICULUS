#include "GridModel.h"
#include <algorithm>

const int GridModel::DEFAULT_GRID_SIZE;

GridModel::GridModel(int cols, int rows)
    : _cols(cols > 0 ? cols : DEFAULT_GRID_SIZE)
    , _rows(rows > 0 ? rows : DEFAULT_GRID_SIZE)
    , _selected(static_cast<std::size_t>(_cols * _rows), false)
{
}

int GridModel::cols() const
{
    return _cols;
}

int GridModel::rows() const
{
    return _rows;
}

int GridModel::pointCount() const
{
    return _cols * _rows;
}

bool GridModel::isValid(int col, int row) const
{
    return col >= 0 && col < _cols && row >= 0 && row < _rows;
}

int GridModel::index(int col, int row) const
{
    return row * _cols + col;
}

bool GridModel::isSelected(int col, int row) const
{
    if (!isValid(col, row)) {
        return false;
    }
    return _selected[static_cast<std::size_t>(index(col, row))];
}

void GridModel::setSelected(int col, int row, bool selected)
{
    if (!isValid(col, row)) {
        return;
    }
    _selected[static_cast<std::size_t>(index(col, row))] = selected;
}

bool GridModel::toggleSelected(int col, int row)
{
    if (!isValid(col, row)) {
        return false;
    }
    const std::size_t idx = static_cast<std::size_t>(index(col, row));
    _selected[idx] = !_selected[idx];
    return _selected[idx];
}

void GridModel::clearSelection()
{
    std::fill(_selected.begin(), _selected.end(), false);
}

void GridModel::selectPoints(const std::vector<Geometry::GridCoord>& coords)
{
    for (std::size_t i = 0; i < coords.size(); ++i) {
        setSelected(coords[i].col, coords[i].row, true);
    }
}

int GridModel::selectedCount() const
{
    int count = 0;
    for (std::size_t i = 0; i < _selected.size(); ++i) {
        if (_selected[i]) {
            ++count;
        }
    }
    return count;
}

std::vector<Geometry::Point2D> GridModel::getSelectedPoints() const
{
    std::vector<Geometry::Point2D> points;
    for (int row = 0; row < _rows; ++row) {
        for (int col = 0; col < _cols; ++col) {
            if (_selected[static_cast<std::size_t>(index(col, row))]) {
                points.push_back(Geometry::Point2D(static_cast<double>(col), static_cast<double>(row)));
            }
        }
    }
    return points;
}
