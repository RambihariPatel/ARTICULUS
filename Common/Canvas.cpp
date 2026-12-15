#include "Canvas.h"
#include <cmath>

std::unique_ptr<Canvas> Canvas::_instance;
const GLfloat Canvas::DEFAULT_POINT_SIZE = 10.0f;
const GLfloat Canvas::DEFAULT_LINE_WIDTH = 1.3f;

namespace
{
    const double TWO_PI = 6.28318530717958647692;
}

Canvas::Canvas()
    : _width(0)
    , _height(0)
{
}

Canvas::~Canvas()
{
}

void Canvas::onMouseMotion(int /*x*/, int /*y*/)
{
    // Default no-op; derived classes that support drag interaction override this method.
}

void Canvas::clear()
{
    glClear(GL_COLOR_BUFFER_BIT);
}

void Canvas::swapBuffers()
{
    glutSwapBuffers();
}

void Canvas::drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue)
{
    drawPointF(static_cast<GLfloat>(cx), static_cast<GLfloat>(cy), red, green, blue);
}

void Canvas::drawPointF(GLfloat cx, GLfloat cy, GLubyte red, GLubyte green, GLubyte blue)
{
    const GLfloat glY = static_cast<GLfloat>(_height) - cy;
    glColor3ub(red, green, blue);
    glBegin(GL_POINTS);
    glVertex2f(cx + 0.5f, glY + 0.5f);
    glEnd();
}

void Canvas::drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue)
{
    drawCircleF(static_cast<GLfloat>(cx),
                static_cast<GLfloat>(cy),
                static_cast<GLfloat>(radius),
                red, green, blue, DEFAULT_LINE_WIDTH);
}

void Canvas::drawCircleF(GLfloat cx, GLfloat cy, GLfloat radius,
                         GLubyte red, GLubyte green, GLubyte blue,
                         GLfloat lineWidth)
{
    if (radius <= 0.0f) {
        return;
    }

    static const int numSlices = 144;
    static const double deltaAngle = TWO_PI / static_cast<double>(numSlices);

    const GLfloat glY = static_cast<GLfloat>(_height) - cy;
    glLineWidth(lineWidth);
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < numSlices; ++i) {
        const double angle = static_cast<double>(i) * deltaAngle;
        const GLfloat vx = cx + 0.5f + radius * static_cast<GLfloat>(std::cos(angle));
        const GLfloat vy = glY + 0.5f + radius * static_cast<GLfloat>(std::sin(angle));
        glVertex2f(vx, vy);
    }
    glEnd();
    glLineWidth(DEFAULT_LINE_WIDTH);
}

void Canvas::drawEllipseF(GLfloat cx, GLfloat cy, GLfloat semiMajor, GLfloat semiMinor,
                          GLfloat angleRadians,
                          GLubyte red, GLubyte green, GLubyte blue,
                          GLfloat lineWidth)
{
    if (semiMajor <= 0.0f || semiMinor <= 0.0f) {
        return;
    }

    static const int numSlices = 180;
    static const double deltaAngle = TWO_PI / static_cast<double>(numSlices);

    const double cosTheta = std::cos(static_cast<double>(angleRadians));
    const double sinTheta = std::sin(static_cast<double>(angleRadians));
    const double h = static_cast<double>(_height);

    glLineWidth(lineWidth);
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < numSlices; ++i) {
        const double t = static_cast<double>(i) * deltaAngle;
        const double localX = static_cast<double>(semiMajor) * std::cos(t);
        const double localY = static_cast<double>(semiMinor) * std::sin(t);

        // Rotate in canvas (Y-down) space first, then flip Y into OpenGL (Y-up) space.
        const double canvasX = static_cast<double>(cx) + (localX * cosTheta - localY * sinTheta);
        const double canvasY = static_cast<double>(cy) + (localX * sinTheta + localY * cosTheta);
        const double glY = h - canvasY;

        glVertex2f(static_cast<GLfloat>(canvasX + 0.5), static_cast<GLfloat>(glY + 0.5));
    }
    glEnd();
    glLineWidth(DEFAULT_LINE_WIDTH);
}

void Canvas::refresh()
{
    glutPostRedisplay();
}

void Canvas::reshape(GLuint width, GLuint height)
{
    _width = width;
    _height = height;
    glViewport(0, 0, static_cast<GLsizei>(_width), static_cast<GLsizei>(_height));
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, static_cast<GLdouble>(_width), 0.0, static_cast<GLdouble>(_height));
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

Canvas& Canvas::GetInstance()
{
    return *_instance.get();
}

void Canvas::SetInstance(Canvas* instance)
{
    _instance.reset(instance);
}

namespace
{
#ifndef GLUTCALLBACK
#define GLUTCALLBACK
#endif

    void GLUTCALLBACK DisplayFunc()
    {
        Canvas::GetInstance().display();
    }

    void GLUTCALLBACK ReshapeFunc(int width, int height)
    {
        if (width > 0 && height > 0) {
            Canvas::GetInstance().reshape(static_cast<GLuint>(width), static_cast<GLuint>(height));
        }
    }

    void GLUTCALLBACK MouseFunc(int button, int state, int x, int y)
    {
        Canvas::GetInstance().onMouseButton(button, state, x, y);
    }

    void GLUTCALLBACK MotionFunc(int x, int y)
    {
        Canvas::GetInstance().onMouseMotion(x, y);
    }

    void GLUTCALLBACK KeyboardFunc(unsigned char key, int x, int y)
    {
        Canvas::GetInstance().onKeyboard(key, x, y);
    }
}

void Canvas::create(GLuint width, GLuint height, const std::string& title)
{
    static const GLfloat backColor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    _width = width;
    _height = height;
    glutInitWindowSize(static_cast<int>(_width), static_cast<int>(_height));
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    glutCreateWindow(title.c_str());
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glClearColor(backColor[0], backColor[1], backColor[2], backColor[3]);
    glEnable(GL_POINT_SMOOTH);
    glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);
    glPointSize(DEFAULT_POINT_SIZE);
    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    glLineWidth(DEFAULT_LINE_WIDTH);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutDisplayFunc(DisplayFunc);
    glutReshapeFunc(ReshapeFunc);
    glutKeyboardFunc(KeyboardFunc);
    glutMouseFunc(MouseFunc);
    glutMotionFunc(MotionFunc);
    Canvas::SetInstance(this);
}
