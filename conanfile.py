from conan import ConanFile
from conan.tools.cmake import CMakeDeps, CMakeToolchain, cmake_layout


class OpenGLShapesDemoConan(ConanFile):
    """Dependencies for the OpenGL Shapes Demo (Conan 2.x)."""

    name = "opengl_shapes_demo"
    version = "1.0"
    package_type = "application"

    settings = "os", "arch", "compiler", "build_type"

    requires = (
        "glfw/3.4",
        # glad 0.1.x provides <glad/glad.h>, used by main.cpp.
        # glad 2.x has a different API/header (<glad/gl.h>).
        "glad/0.1.36",
    )

    default_options = {
        "glfw/*:shared": False,
        "glad/*:shared": False,
        "glad/*:spec": "gl",
        "glad/*:gl_profile": "core",
        "glad/*:gl_version": "3.3",
    }

    def layout(self):
        cmake_layout(self)

    def generate(self):
        CMakeDeps(self).generate()
        CMakeToolchain(self).generate()
