#include "MyCanvas.h"
#include <iostream>

int main(int argc, char** argv)
{
    std::cout << "=== Extra Credit: Best-Fit Ellipse ===" << std::endl;
    std::cout << "Controls:" << std::endl;
    std::cout << "  Left-click grid dot : Toggle point selection (gray <-> blue)" << std::endl;
    std::cout << "  G                   : Generate direct least-squares best-fit ellipse" << std::endl;
    std::cout << "  C                   : Clear selection and fitted ellipse" << std::endl;
    std::cout << "  ESC                 : Exit" << std::endl;

    glutInit(&argc, argv);

    MyCanvas* canvas = new MyCanvas();
    canvas->create(512, 512, "Extra Credit - Best-Fit Ellipse");

    glutMainLoop();
    return 0;
}
