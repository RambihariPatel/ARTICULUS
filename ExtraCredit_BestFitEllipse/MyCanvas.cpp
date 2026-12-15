#include "MyCanvas.h"
#include <cstdlib>
#include <iomanip>
#include <iostream>

const GLfloat MyCanvas::FITTED_ELLIPSE_LINE_WIDTH = 2.5f;

MyCanvas::MyCanvas()
    : _grid(GridModel::DEFAULT_GRID_SIZE, GridModel::DEFAULT_GRID_SIZE)
    , _mapper(GridModel::DEFAULT_GRID_SIZE, GridModel::DEFAULT_GRID_SIZE)
    , _showFittedEllipse(false)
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
    _showFittedEllipse = false;
    _fitResult = EllipseFitResult();
}

void MyCanvas::generateBestFitEllipse()
{
    const std::vector<Geometry::Point2D> selected = _grid.getSelectedPoints();
    _fitResult = EllipseFitter::fit(selected);

    if (_fitResult.succeeded()) {
        _showFittedEllipse = true;
        const double angleDeg = _fitResult.ellipse.angleRadians * (180.0 / Geometry::PI);
        std::cout << std::fixed << std::setprecision(4)
                  << "[Extra Credit] Best-fit ellipse from " << selected.size() << " points: "
                  << "Center=(" << _fitResult.ellipse.center.x << ", " << _fitResult.ellipse.center.y << "), "
                  << "SemiMajor=" << _fitResult.ellipse.semiMajor << ", "
                  << "SemiMinor=" << _fitResult.ellipse.semiMinor << ", "
                  << "Angle=" << angleDeg << " deg, "
                  << "RMS Sampson Error=" << _fitResult.rmsSampsonError << " grid units" << std::endl;
    } else {
        _showFittedEllipse = false;
        std::cout << "[Extra Credit] Fit failed (" << selected.size() << " selected): "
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

void MyCanvas::renderFittedEllipse()
{
    if (!_showFittedEllipse || !_fitResult.succeeded()) {
        return;
    }

    const Geometry::Point2D centerCanvas = _mapper.gridToCanvas(_fitResult.ellipse.center);
    const GLfloat semiMajorPx = static_cast<GLfloat>(_mapper.gridDistanceToCanvas(_fitResult.ellipse.semiMajor));
    const GLfloat semiMinorPx = static_cast<GLfloat>(_mapper.gridDistanceToCanvas(_fitResult.ellipse.semiMinor));
    const GLfloat angleRad = static_cast<GLfloat>(_fitResult.ellipse.angleRadians);
    const Geometry::ColorRGB& color = Geometry::Palette::FittedCurveRed;

    drawEllipseF(static_cast<GLfloat>(centerCanvas.x),
                 static_cast<GLfloat>(centerCanvas.y),
                 semiMajorPx,
                 semiMinorPx,
                 angleRad,
                 color.r, color.g, color.b,
                 FITTED_ELLIPSE_LINE_WIDTH);
}

void MyCanvas::display()
{
    _mapper.setCanvasSize(static_cast<int>(_width), static_cast<int>(_height));

    clear();
    renderGrid();
    renderFittedEllipse();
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
        generateBestFitEllipse();
        refresh();
        break;
    case 'c':
    case 'C':
        clearAll();
        std::cout << "[Extra Credit] Grid cleared." << std::endl;
        refresh();
        break;
    case 27: // ESC
        std::exit(0);
        break;
    default:
        break;
    }
}
