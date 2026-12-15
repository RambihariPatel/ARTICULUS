cmake_minimum_required(VERSION 3.10)
project(ArticulusCppAssignment LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

set(COMMON_LOGIC_SOURCES
    Common/CoordinateMapper.cpp
    Common/GeometryUtils.cpp
    Common/GridModel.cpp
)

# Standalone headless algorithm unit tests (no OpenGL/GLUT required)
add_executable(AlgorithmUnitTests
    Tests/test_algorithms.cpp
    ${COMMON_LOGIC_SOURCES}
    Problem1_CircleRasterization/CircleRasterizer.cpp
    Problem2_BestFitCircle/CircleFitter.cpp
    ExtraCredit_BestFitEllipse/EllipseFitter.cpp
)
target_include_directories(AlgorithmUnitTests PRIVATE
    Common
    Problem1_CircleRasterization
    Problem2_BestFitCircle
    ExtraCredit_BestFitEllipse
)

# Interactive OpenGL/GLUT applications
find_package(OpenGL)
if(WIN32)
    set(GLUT_LIBRARIES "${CMAKE_SOURCE_DIR}/Common/glut32.lib" opengl32 glu32 winmm)
    set(GLUT_DEFS GLUT_DISABLE_ATEXIT_HACK)
    set(HAS_GLUT TRUE)
else()
    find_package(GLUT)
    if(GLUT_FOUND AND OpenGL_FOUND)
        set(GLUT_LIBRARIES ${GLUT_LIBRARIES} ${OPENGL_LIBRARIES})
        set(HAS_GLUT TRUE)
    endif()
endif()

if(HAS_GLUT)
    function(add_glut_app TARGET_NAME DIR_NAME EXTRA_SRC)
        add_executable(${TARGET_NAME}
            ${DIR_NAME}/main.cpp
            ${DIR_NAME}/MyCanvas.cpp
            ${DIR_NAME}/${EXTRA_SRC}
            Common/Canvas.cpp
            ${COMMON_LOGIC_SOURCES}
        )
        target_include_directories(${TARGET_NAME} PRIVATE Common ${DIR_NAME})
        if(DEFINED GLUT_DEFS)
            target_compile_definitions(${TARGET_NAME} PRIVATE ${GLUT_DEFS})
        endif()
        target_link_libraries(${TARGET_NAME} PRIVATE ${GLUT_LIBRARIES})
    endfunction()

    add_glut_app(Problem1_CircleRasterization Problem1_CircleRasterization CircleRasterizer.cpp)
    add_glut_app(Problem2_BestFitCircle Problem2_BestFitCircle CircleFitter.cpp)
    add_glut_app(ExtraCredit_BestFitEllipse ExtraCredit_BestFitEllipse EllipseFitter.cpp)
endif()
