#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
#include "CoordinateMapper.h"
#include "GridModel.h"
#include "CircleRasterizer.h"

//! Interactive canvas for Problem 1: Circle Rasterization.
//! Displays a 20 x 20 grid of points, supports click-and-drag circle definition
//! without snapping to grid coordinates, highlights nearest-neighbor grid points
//! on release, and renders the original, inner, and outer circles.
class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();

    void reshape(GLuint width, GLuint height) override;
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMotion(int x, int y) override;

private:
    void resetState();
    void renderGrid();
    void renderCircles();

private:
    static const GLfloat ORIGINAL_CIRCLE_LINE_WIDTH;
    static const GLfloat BOUNDING_CIRCLE_LINE_WIDTH;
    static const GLfloat PREVIEW_CIRCLE_LINE_WIDTH;

    GridModel _grid;
    CoordinateMapper _mapper;

    bool _isDragging;
    bool _hasCompletedCircle;
    Geometry::Point2D _circleCenterGrid;
    double _circleRadiusGrid;
    RasterizationResult _rasterResult;
};

#endif // MyCanvas_h
