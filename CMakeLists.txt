cmake_minimum_required(VERSION 3.21)
project(OpenGLShapesDemo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)

add_executable(opengl_shapes main.cpp)
target_link_libraries(opengl_shapes PRIVATE glfw glad::glad OpenGL::GL)

target_compile_options(opengl_shapes PRIVATE -Wall -Wextra -Wpedantic)
