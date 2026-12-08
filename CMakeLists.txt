cmake_minimum_required(VERSION 3.16)

# Sets project name
project(projects_mipmages LANGUAGES CXX C)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Sets C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Specifies required Qt components
find_package(Qt6 REQUIRED COMPONENTS Core)
find_package(Qt6 REQUIRED COMPONENTS Gui)
find_package(Qt6 REQUIRED COMPONENTS OpenGL)
find_package(Qt6 REQUIRED COMPONENTS OpenGLWidgets)
find_package(Qt6 REQUIRED COMPONENTS Xml)

# Allows you to include files from within those directories, without prefixing their filepaths
include_directories(src)

# Specifies .cpp and .h files to be passed to the compiler
add_executable(${PROJECT_NAME}
    src/main.cpp

    src/realtime.cpp
    src/mainwindow.cpp
    src/settings.cpp
    src/utils/scenefilereader.cpp
    src/utils/sceneparser.cpp

    src/mainwindow.h
    src/realtime.h
    src/settings.h
    src/utils/scenedata.h
    src/utils/scenefilereader.h
    src/utils/sceneparser.h
    src/utils/shaderloader.h
    src/utils/aspectratiowidget/aspectratiowidget.hpp
    src/utils/shapes/Shape.cpp src/utils/shapes/Shape.h src/utils/shapes/Cone.cpp src/utils/shapes/Cone.h src/utils/shapes/Cube.cpp src/utils/shapes/Cube.h src/utils/shapes/Cylinder.cpp src/utils/shapes/Cylinder.h src/utils/shapes/Sphere.cpp src/utils/shapes/Sphere.h src/utils/shapes/Tet.cpp src/utils/shapes/Tet.h src/utils/shapes/Triangle.cpp src/utils/shapes/Triangle.h
    src/bufhandler.h src/bufhandler.cpp
    src/camera.h src/camera.cpp
    src/keyhandler.h src/keyhandler.cpp
    src/utils/meshutils.h src/utils/meshutils.cpp
    src/renderer.h src/renderer.cpp
    src/utils/fbohandler.h src/utils/fbohandler.cpp
    src/utils/shapes/Quad.h src/utils/shapes/Quad.cpp
    src/utils/portal.h src/utils/portal.cpp
    src/mipmage_scene.h src/mipmage_scene.cpp
    src/skeleton.cpp
    src/skeleton.h
    src/linearskinning.cpp
    src/linearskinning.h
    src/animation.cpp
    src/animation.h

)

# GLM: this creates its library and allows you to `#include "glm/..."`
add_subdirectory(glm)

# GLEW: this creates its library and allows you to `#include "GL/glew.h"`
add_library(StaticGLEW STATIC glew/src/glew.c
    src/utils/shapes/shape.h src/utils/shapes/shape.cpp

)
include_directories(${PROJECT_NAME} PRIVATE glew/include)

# Specifies libraries to be linked (Qt components, glew, etc)
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt::Core
    Qt::Gui
    Qt::OpenGL
    Qt::OpenGLWidgets
    Qt::Xml
    StaticGLEW
)

# Specifies other files
qt6_add_resources(${PROJECT_NAME} "Resources"
    PREFIX
        "/"
    FILES
        resources/shaders/default.frag
        resources/shaders/default.vert
        resources/shaders/portal.frag
        resources/shaders/portal.vert
        resources/shaders/skin.frag
        resources/shaders/skin.vert
        resources/shaders/bright.frag
        resources/shaders/blur.frag
        resources/shaders/combine.frag
        resources/shaders/bloom.vert

)

# GLEW: this provides support for Windows (including 64-bit)
if (WIN32)
  add_compile_definitions(GLEW_STATIC)
  target_link_libraries(${PROJECT_NAME} PRIVATE
    opengl32
    glu32
  )
endif()

# Set this flag to silence warnings on Windows
if (MSVC OR MSYS OR MINGW)
  set(CMAKE_CXX_FLAGS "-Wno-volatile")
endif()
# Set this flag to silence warnings on MacOS
if (APPLE)
  set(CMAKE_CXX_FLAGS "-Wno-deprecated-volatile")
endif()
