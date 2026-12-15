#include "MyCanvas.h"
#include <iostream>

int main(int argc, char** argv)
{
    std::cout << "=== Problem 1: Circle Rasterization ===" << std::endl;
    std::cout << "Controls:" << std::endl;
    std::cout << "  Left-click & drag : Draw a circle (center on press, radius while dragging)" << std::endl;
    std::cout << "  Release left btn  : Rasterize circle and show inner/outer bounding circles" << std::endl;
    std::cout << "  C                 : Clear canvas" << std::endl;
    std::cout << "  ESC               : Exit" << std::endl;

    glutInit(&argc, argv);

    MyCanvas* canvas = new MyCanvas();
    canvas->create(512, 512, "Problem 1 - Circle Rasterization");

    glutMainLoop();
    return 0;
}
