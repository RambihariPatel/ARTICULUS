#include "MyCanvas.h"
#include <cstdlib>
#include <iomanip>
#include <iostream>

const GLfloat MyCanvas::ORIGINAL_CIRCLE_LINE_WIDTH = 3.5f;
const GLfloat MyCanvas::BOUNDING_CIRCLE_LINE_WIDTH = 1.3f;
const GLfloat MyCanvas::PREVIEW_CIRCLE_LINE_WIDTH = 1.8f;

MyCanvas::MyCanvas()
    : _grid(GridModel::DEFAULT_GRID_SIZE, GridModel::DEFAULT_GRID_SIZE)
    , _mapper(GridModel::DEFAULT_GRID_SIZE, GridModel::DEFAULT_GRID_SIZE)
    , _isDragging(false)
    , _hasCompletedCircle(false)
    , _circleCenterGrid(0.0, 0.0)
    , _circleRadiusGrid(0.0)
{
}

MyCanvas::~MyCanvas()
{
}

void MyCanvas::reshape(GLuint width, GLuint height)
{
    Canvas::reshape(width, height);
    _mapper.setCanvasSize(static_cast<int>(width), static_cast<int>(height));
}

void MyCanvas::resetState()
{
    _grid.clearSelection();
    _isDragging = false;
    _hasCompletedCircle = false;
    _circleRadiusGrid = 0.0;
    _rasterResult = RasterizationResult();
}

void MyCanvas::renderGrid()
{
    for (int row = 0; row < _grid.rows(); ++row) {
        for (int col = 0; col < _grid.cols(); ++col) {
            const Geometry::Point2D canvasPt = _mapper.gridToCanvas(col, row);
            const Geometry::ColorRGB& color = _grid.isSelected(col, row)
                ? Geometry::Palette::SelectedBlue
                : Geometry::Palette::GridGray;

            drawPointF(static_cast<GLfloat>(canvasPt.x),
                       static_cast<GLfloat>(canvasPt.y),
                       color.r, color.g, color.b);
        }
    }
}

void MyCanvas::renderCircles()
{
    const Geometry::Point2D centerCanvas = _mapper.gridToCanvas(_circleCenterGrid);
    const GLfloat cx = static_cast<GLfloat>(centerCanvas.x);
    const GLfloat cy = static_cast<GLfloat>(centerCanvas.y);

    if (_isDragging) {
        const GLfloat previewRadiusPx = static_cast<GLfloat>(_mapper.gridDistanceToCanvas(_circleRadiusGrid));
        if (previewRadiusPx > 0.5f) {
            const Geometry::ColorRGB& c = Geometry::Palette::PreviewCircleBlue;
            drawCircleF(cx, cy, previewRadiusPx, c.r, c.g, c.b, PREVIEW_CIRCLE_LINE_WIDTH);
        }
        return;
    }

    if (!_hasCompletedCircle) {
        return;
    }

    // 1. Original user-specified circle: thick blue pen
    const GLfloat origRadiusPx = static_cast<GLfloat>(_mapper.gridDistanceToCanvas(_circleRadiusGrid));
    if (origRadiusPx > 0.5f) {
        const Geometry::ColorRGB& c = Geometry::Palette::OriginalCircleBlue;
        drawCircleF(cx, cy, origRadiusPx, c.r, c.g, c.b, ORIGINAL_CIRCLE_LINE_WIDTH);
    }

    // 2. Inner and outer bounding circles for the highlighted points: thin red pen
    if (_rasterResult.hasBounds) {
        const Geometry::ColorRGB& red = Geometry::Palette::BoundingCircleRed;
        const GLfloat innerPx = static_cast<GLfloat>(_mapper.gridDistanceToCanvas(_rasterResult.innerRadius));
        const GLfloat outerPx = static_cast<GLfloat>(_mapper.gridDistanceToCanvas(_rasterResult.outerRadius));

        if (innerPx > 0.5f) {
            drawCircleF(cx, cy, innerPx, red.r, red.g, red.b, BOUNDING_CIRCLE_LINE_WIDTH);
        }
        if (outerPx > 0.5f) {
            drawCircleF(cx, cy, outerPx, red.r, red.g, red.b, BOUNDING_CIRCLE_LINE_WIDTH);
        }
    }
}

void MyCanvas::display()
{
    _mapper.setCanvasSize(static_cast<int>(_width), static_cast<int>(_height));

    clear();
    renderGrid();
    renderCircles();
    swapBuffers();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON) {
        return;
    }

    _mapper.setCanvasSize(static_cast<int>(_width), static_cast<int>(_height));

    if (state == GLUT_DOWN) {
        // Return the grid to its original state and begin a new circle at the exact click location.
        resetState();
        _circleCenterGrid = _mapper.canvasToGrid(static_cast<double>(x), static_cast<double>(y));
        _circleRadiusGrid = 0.0;
        _isDragging = true;
        refresh();
    } else if (state == GLUT_UP && _isDragging) {
        const Geometry::Point2D releaseGrid = _mapper.canvasToGrid(static_cast<double>(x), static_cast<double>(y));
        _circleRadiusGrid = Geometry::distance(_circleCenterGrid, releaseGrid);
        _isDragging = false;

        _rasterResult = CircleRasterizer::rasterize(
            _circleCenterGrid, _circleRadiusGrid, _grid.cols(), _grid.rows());
        _grid.selectPoints(_rasterResult.highlightedPoints);
        _hasCompletedCircle = true;

        std::cout << std::fixed << std::setprecision(3)
                  << "[Problem 1] Center (grid): (" << _circleCenterGrid.x << ", " << _circleCenterGrid.y
                  << "), Radius: " << _circleRadiusGrid
                  << ", Highlighted points: " << _rasterResult.highlightedPoints.size();
        if (_rasterResult.hasBounds) {
            std::cout << ", Inner R: " << _rasterResult.innerRadius
                      << ", Outer R: " << _rasterResult.outerRadius;
        }
        std::cout << std::endl;

        refresh();
    }
}

void MyCanvas::onMouseMotion(int x, int y)
{
    if (!_isDragging) {
        return;
    }

    const Geometry::Point2D currentGrid = _mapper.canvasToGrid(static_cast<double>(x), static_cast<double>(y));
    _circleRadiusGrid = Geometry::distance(_circleCenterGrid, currentGrid);
    refresh();
}

void MyCanvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/)
{
    switch (key) {
    case 'c':
    case 'C':
        resetState();
        std::cout << "[Problem 1] Grid cleared." << std::endl;
        refresh();
        break;
    case 27: // ESC
        std::exit(0);
        break;
    default:
        break;
    }
}
