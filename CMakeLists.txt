cmake_minimum_required(VERSION 3.16)
project(hw3)
set(CMAKE_CXX_STANDARD 17)

find_package(GLEW REQUIRED)
find_package(glfw3 REQUIRED)
find_package(OpenGL REQUIRED)

# all sources

set(APP
        include/app/App.h
        include/app/Window.h
        src/app/App.cpp
        src/app/Window.cpp
)

set(BRDF
        include/brdf/Light.h
        include/brdf/MerlBRDF.h
        include/brdf/MerlTexture.h
        src/brdf/MerlBRDF.cpp
        src/brdf/MerlTexture.cpp
)

set(GLAD
        include/glad/glad.h
        include/KHR/khrplatform.h
        src/glad/glad.c
)

set(UTIL
        include/util/Camera.h
        include/util/Shader.h
)

set(SHAPE
        include/shape/CinquefoilKnot.h
        include/shape/Cube.h
        include/shape/Cylinder.h
        include/shape/GLShape.h
        include/shape/Line.h
        include/shape/Mesh.h
        include/shape/MobiusStrip.h
        include/shape/Octahedron.h
        include/shape/Pedestal.h
        include/shape/Renderable.h
        include/shape/RoundedCube.h
        include/shape/Sphere.h
        include/shape/Teapot.h
        include/shape/Tetrahedron.h
        include/shape/Torus.h
        include/shape/TrefoilKnot.h
        src/shape/Cube.cpp
        src/shape/Cylinder.cpp
        src/shape/GLShape.cpp
        src/shape/Line.cpp
        src/shape/Mesh.cpp
        src/shape/MobiusStrip.cpp
        src/shape/Octahedron.cpp
        src/shape/Pedestal.cpp
        src/shape/Renderable.cpp
        src/shape/RoundedCube.cpp
        src/shape/Sphere.cpp
        src/shape/Teapot.cpp
        src/shape/Tetrahedron.cpp
        src/shape/Torus.cpp
        src/shape/TrefoilKnot.cpp
)

set(ALL_INCLUDE_DIRS
        ${GLEW_INCLUDE_DIRS}
        ${OPENGL_INCLUDE_DIR}
        ${OPENGL_EGL_INCLUDE_DIRS}
        include
)

set(ALL_SOURCE_FILES
        ${APP}
        ${BRDF}
        ${GLAD}
        ${SHAPE}
        ${UTIL}
        src/main.cpp
)

set(ALL_LIBRARIES
        dl
        GLEW::GLEW
        glfw
        OpenGL::GL
        OpenGL::OpenGL
        OpenGL::GLU
        OpenGL::GLX
        OpenGL::EGL
        pthread
)

# all definitions and options

set(ALL_COMPILE_DEFS
        -DWINDOW_NAME="${PROJECT_NAME}"
)

set(ALL_COMPILE_OPTS
        -Wpessimizing-move
        -Wredundant-move
)

# executable target(s)

set(EXECUTABLE ${PROJECT_NAME})
add_executable(${EXECUTABLE} ${ALL_SOURCE_FILES})
target_compile_definitions(${EXECUTABLE} PUBLIC ${ALL_COMPILE_DEFS})
target_compile_options(${EXECUTABLE} PUBLIC ${ALL_COMPILE_OPTS})
target_include_directories(${EXECUTABLE} PUBLIC ${ALL_INCLUDE_DIRS})
target_link_libraries(${EXECUTABLE} ${ALL_LIBRARIES})

# CPU-only test program for MERL loader (Phase 5/6).
add_executable(test_merl_load
        tools/test_merl_load.cpp
        src/brdf/MerlBRDF.cpp
)
target_include_directories(test_merl_load PUBLIC include)
