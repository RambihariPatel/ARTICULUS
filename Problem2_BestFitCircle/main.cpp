#include "MyCanvas.h"
#include <iostream>

int main(int argc, char** argv)
{
    std::cout << "=== Problem 2: Best-Fit Circle ===" << std::endl;
    std::cout << "Controls:" << std::endl;
    std::cout << "  Left-click grid dot : Toggle point selection (gray <-> blue)" << std::endl;
    std::cout << "  G                   : Generate geometric least-squares best-fit circle" << std::endl;
    std::cout << "  C                   : Clear selection and fitted circle" << std::endl;
    std::cout << "  ESC                 : Exit" << std::endl;

    glutInit(&argc, argv);

    MyCanvas* canvas = new MyCanvas();
    canvas->create(512, 512, "Problem 2 - Best-Fit Circle");

    glutMainLoop();
    return 0;
}
