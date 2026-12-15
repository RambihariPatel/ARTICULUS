#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
#include "CoordinateMapper.h"
#include "GridModel.h"
#include "EllipseFitter.h"

//! Interactive canvas for Extra Credit: Best-Fit Ellipse.
//! Displays a 20 x 20 grid of toggleable points (gray <-> blue).
//! Pressing 'G' computes and displays the direct least-squares best-fit ellipse;
//! pressing 'C' clears all selections and removes the fitted ellipse.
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
    void generateBestFitEllipse();
    void clearAll();
    void renderGrid();
    void renderFittedEllipse();

private:
    static const GLfloat FITTED_ELLIPSE_LINE_WIDTH;

    GridModel _grid;
    CoordinateMapper _mapper;
    EllipseFitResult _fitResult;
    bool _showFittedEllipse;
};

#endif // MyCanvas_h
