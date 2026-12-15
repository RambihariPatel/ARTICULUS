#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
#include "CoordinateMapper.h"
#include "GridModel.h"
#include "CircleFitter.h"

//! Interactive canvas for Problem 2: Best-Fit Circle.
//! Displays a 20 x 20 grid of toggleable points (gray <-> blue).
//! Pressing 'G' computes and displays the geometric least-squares best-fit circle;
//! pressing 'C' clears all selections and removes the fitted circle.
class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();

    void reshape(GLuint width, GLuint height) override;
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;

private:
    void generateBestFitCircle();
    void clearAll();
    void renderGrid();
    void renderFittedCircle();

private:
    static const GLfloat FITTED_CIRCLE_LINE_WIDTH;

    GridModel _grid;
    CoordinateMapper _mapper;
    CircleFitResult _fitResult;
    bool _showFittedCircle;
};

#endif // MyCanvas_h
