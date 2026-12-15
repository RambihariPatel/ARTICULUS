#include "MyCanvas.h"
#include <cstdlib>
#include <iomanip>
#include <iostream>

const GLfloat MyCanvas::FITTED_CIRCLE_LINE_WIDTH = 2.5f;

MyCanvas::MyCanvas()
    : _grid(GridModel::DEFAULT_GRID_SIZE, GridModel::DEFAULT_GRID_SIZE)
    , _mapper(GridModel::DEFAULT_GRID_SIZE, GridModel::DEFAULT_GRID_SIZE)
    , _showFittedCircle(false)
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

void MyCanvas::clearAll()
{
    _grid.clearSelection();
    _showFittedCircle = false;
    _fitResult = CircleFitResult();
}

void MyCanvas::generateBestFitCircle()
{
    const std::vector<Geometry::Point2D> selected = _grid.getSelectedPoints();
    _fitResult = CircleFitter::fit(selected);

    if (_fitResult.succeeded()) {
        _showFittedCircle = true;
        std::cout << std::fixed << std::setprecision(4)
                  << "[Problem 2] Best-fit circle from " << selected.size() << " points: "
                  << "Center=(" << _fitResult.circle.center.x << ", " << _fitResult.circle.center.y << "), "
                  << "Radius=" << _fitResult.circle.radius << ", "
                  << "RMS Error=" << _fitResult.rmsError << " grid units "
                  << "(LM iters=" << _fitResult.lmIterations << ")" << std::endl;
    } else {
        _showFittedCircle = false;
        std::cout << "[Problem 2] Fit failed (" << selected.size() << " selected): "
                  << _fitResult.message << std::endl;
    }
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

void MyCanvas::renderFittedCircle()
{
    if (!_showFittedCircle || !_fitResult.succeeded()) {
        return;
    }

    const Geometry::Point2D centerCanvas = _mapper.gridToCanvas(_fitResult.circle.center);
    const GLfloat radiusPx = static_cast<GLfloat>(_mapper.gridDistanceToCanvas(_fitResult.circle.radius));
    const Geometry::ColorRGB& color = Geometry::Palette::FittedCurveRed;

    drawCircleF(static_cast<GLfloat>(centerCanvas.x),
                static_cast<GLfloat>(centerCanvas.y),
                radiusPx,
                color.r, color.g, color.b,
                FITTED_CIRCLE_LINE_WIDTH);
}

void MyCanvas::display()
{
    _mapper.setCanvasSize(static_cast<int>(_width), static_cast<int>(_height));

    clear();
    renderGrid();
    renderFittedCircle();
    swapBuffers();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) {
        return;
    }

    _mapper.setCanvasSize(static_cast<int>(_width), static_cast<int>(_height));

    Geometry::GridCoord hit;
    if (_mapper.hitTestGridPoint(static_cast<double>(x), static_cast<double>(y), hit)) {
        _grid.toggleSelected(hit.col, hit.row);
        refresh();
    }
}

void MyCanvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/)
{
    switch (key) {
    case 'g':
    case 'G':
        generateBestFitCircle();
        refresh();
        break;
    case 'c':
    case 'C':
        clearAll();
        std::cout << "[Problem 2] Grid cleared." << std::endl;
        refresh();
        break;
    case 27: // ESC
        std::exit(0);
        break;
    default:
        break;
    }
}
