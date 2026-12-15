#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr int kWindowWidth = 900;
constexpr int kWindowHeight = 700;
constexpr float kPi = 3.14159265358979323846f;

struct Vertex {
    float x;
    float y;
    float r;
    float g;
    float b;
};

enum class Shape {
    Quadrilateral,
    Fan,
    Pentagon
};

enum class ColorMode {
    ShaderConstant = 0,
    Uniform = 1,
    Gradient = 2
};

Shape gShape = Shape::Quadrilateral;
ColorMode gColorMode = ColorMode::ShaderConstant;

Vertex makeVertex(float x, float y, const std::array<float, 3>& color) {
    return {x, y, color[0], color[1], color[2]};
}

std::array<float, 3> hsvToRgb(float h, float s = 0.88f, float v = 1.0f) {
    h = h - std::floor(h);
    const float c = v * s;
    const float h6 = h * 6.0f;
    const float x = c * (1.0f - std::fabs(std::fmod(h6, 2.0f) - 1.0f));
    const float m = v - c;

    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;

    if (h6 < 1.0f)      { r = c; g = x; b = 0.0f; }
    else if (h6 < 2.0f) { r = x; g = c; b = 0.0f; }
    else if (h6 < 3.0f) { r = 0.0f; g = c; b = x; }
    else if (h6 < 4.0f) { r = 0.0f; g = x; b = c; }
    else if (h6 < 5.0f) { r = x; g = 0.0f; b = c; }
    else                { r = c; g = 0.0f; b = x; }

    return {r + m, g + m, b + m};
}

void addTriangle(std::vector<Vertex>& out,
                 const Vertex& a,
                 const Vertex& b,
                 const Vertex& c) {
    out.push_back(a);
    out.push_back(b);
    out.push_back(c);
}

std::vector<Vertex> makeQuadrilateral() {
    // Four different corner colors. The quadrilateral is split into two triangles.
    const Vertex a = makeVertex(-0.68f, -0.52f, {1.0f, 0.12f, 0.12f});
    const Vertex b = makeVertex( 0.68f, -0.52f, {0.12f, 1.0f, 0.20f});
    const Vertex c = makeVertex( 0.68f,  0.52f, {0.12f, 0.35f, 1.0f});
    const Vertex d = makeVertex(-0.68f,  0.52f, {1.0f, 0.85f, 0.10f});

    std::vector<Vertex> vertices;
    vertices.reserve(6);
    addTriangle(vertices, a, b, c);
    addTriangle(vertices, a, c, d);
    return vertices;
}

std::vector<Vertex> makeFan() {
    // A triangle fan made from 12 triangular sectors around one center point.
    constexpr int kSectors = 12;
    constexpr float kRadius = 0.76f;

    const Vertex center = makeVertex(0.0f, 0.0f, {1.0f, 1.0f, 1.0f});
    std::array<Vertex, kSectors> rim{};

    for (int i = 0; i < kSectors; ++i) {
        const float angle = -kPi / 2.0f + (2.0f * kPi * static_cast<float>(i))
                                              / static_cast<float>(kSectors);
        const float x = kRadius * std::cos(angle);
        const float y = kRadius * std::sin(angle);
        rim[static_cast<std::size_t>(i)] = makeVertex(
            x, y, hsvToRgb(static_cast<float>(i) / static_cast<float>(kSectors)));
    }

    std::vector<Vertex> vertices;
    vertices.reserve(kSectors * 3);
    for (int i = 0; i < kSectors; ++i) {
        const int next = (i + 1) % kSectors;
        addTriangle(vertices, center,
                    rim[static_cast<std::size_t>(i)],
                    rim[static_cast<std::size_t>(next)]);
    }
    return vertices;
}

std::vector<Vertex> makePentagon() {
    // Five equal sides: the vertices lie on a circle at 72-degree intervals.
    constexpr int kSides = 5;
    constexpr float kRadius = 0.76f;

    const Vertex center = makeVertex(0.0f, 0.0f, {1.0f, 1.0f, 1.0f});
    std::array<Vertex, kSides> corners{};

    for (int i = 0; i < kSides; ++i) {
        const float angle = kPi / 2.0f + (2.0f * kPi * static_cast<float>(i))
                                           / static_cast<float>(kSides);
        corners[static_cast<std::size_t>(i)] = makeVertex(
            kRadius * std::cos(angle),
            kRadius * std::sin(angle),
            hsvToRgb(static_cast<float>(i) / static_cast<float>(kSides)));
    }

    // The pentagon is split into five triangles sharing the center.
    std::vector<Vertex> vertices;
    vertices.reserve(kSides * 3);
    for (int i = 0; i < kSides; ++i) {
        const int next = (i + 1) % kSides;
        addTriangle(vertices, center,
                    corners[static_cast<std::size_t>(i)],
                    corners[static_cast<std::size_t>(next)]);
    }
    return vertices;
}

std::vector<Vertex> buildShape(Shape shape) {
    switch (shape) {
        case Shape::Quadrilateral: return makeQuadrilateral();
        case Shape::Fan:           return makeFan();
        case Shape::Pentagon:      return makePentagon();
    }
    return makeQuadrilateral();
}

GLuint compileShader(GLenum type, const char* source) {
    const GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (success != GL_TRUE) {
        GLint logLength = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
        std::string log(static_cast<std::size_t>(logLength > 0 ? logLength : 1), '\0');
        glGetShaderInfoLog(shader, logLength, nullptr, log.data());
        glDeleteShader(shader);
        throw std::runtime_error("Shader compilation failed:\n" + log);
    }
    return shader;
}

GLuint createShaderProgram() {
    // Vertex shader: forwards each vertex's color to the fragment shader.
    const char* vertexSource = R"GLSL(
        #version 330 core
        layout (location = 0) in vec2 aPosition;
        layout (location = 1) in vec3 aColor;

        out vec3 vColor;

        void main() {
            gl_Position = vec4(aPosition, 0.0, 1.0);
            vColor = aColor;
        }
    )GLSL";

    // Mode 0: a constant written in the shader.
    // Mode 1: a flat color received from the application through a uniform.
    // Mode 2: interpolated colors received from the vertices.
    const char* fragmentSource = R"GLSL(
        #version 330 core
        in vec3 vColor;

        uniform int uColorMode;
        uniform vec4 uUniformColor;

        out vec4 FragColor;

        void main() {
            if (uColorMode == 0) {
                FragColor = vec4(0.95, 0.28, 0.16, 1.0);
            } else if (uColorMode == 1) {
                FragColor = uUniformColor;
            } else {
                FragColor = vec4(vColor, 1.0);
            }
        }
    )GLSL";

    const GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexSource);
    const GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentSource);

    const GLuint program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    GLint success = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (success != GL_TRUE) {
        GLint logLength = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
        std::string log(static_cast<std::size_t>(logLength > 0 ? logLength : 1), '\0');
        glGetProgramInfoLog(program, logLength, nullptr, log.data());
        glDeleteProgram(program);
        throw std::runtime_error("Shader program linking failed:\n" + log);
    }

    return program;
}

void framebufferSizeCallback(GLFWwindow*, int width, int height) {
    // Keep the drawing area square so figures are not stretched when resizing.
    const int side = (width < height) ? width : height;
    const int x = (width - side) / 2;
    const int y = (height - side) / 2;
    glViewport(x, y, side, side);
}

void keyCallback(GLFWwindow* window, int key, int, int action, int) {
    if (action != GLFW_PRESS) {
        return;
    }

    switch (key) {
        case GLFW_KEY_ESCAPE:
            glfwSetWindowShouldClose(window, GLFW_TRUE);
            break;
        case GLFW_KEY_1:
            gShape = Shape::Quadrilateral;
            std::cout << "Shape: quadrilateral\n";
            break;
        case GLFW_KEY_2:
            gShape = Shape::Fan;
            std::cout << "Shape: triangle fan\n";
            break;
        case GLFW_KEY_3:
            gShape = Shape::Pentagon;
            std::cout << "Shape: regular pentagon\n";
            break;
        case GLFW_KEY_F1:
            gColorMode = ColorMode::ShaderConstant;
            std::cout << "Color: constant in fragment shader\n";
            break;
        case GLFW_KEY_F2:
            gColorMode = ColorMode::Uniform;
            std::cout << "Color: fragment-shader uniform\n";
            break;
        case GLFW_KEY_F3:
            gColorMode = ColorMode::Gradient;
            std::cout << "Color: vertex gradient\n";
            break;
        default:
            break;
    }
}

} // namespace

int main() {
    if (glfwInit() != GLFW_TRUE) {
        std::cerr << "Failed to initialize GLFW.\n";
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(
        kWindowWidth, kWindowHeight, "OpenGL: shapes and color modes", nullptr, nullptr);
    if (window == nullptr) {
        std::cerr << "Failed to create a GLFW window.\n";
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetKeyCallback(window, keyCallback);
    glfwSwapInterval(1);

    if (gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)) == 0) {
        std::cerr << "Failed to initialize GLAD.\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    try {
        const GLuint program = createShaderProgram();
        const GLint colorModeLocation = glGetUniformLocation(program, "uColorMode");
        const GLint uniformColorLocation = glGetUniformLocation(program, "uUniformColor");

        GLuint vao = 0;
        GLuint vbo = 0;
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);

        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);

        std::vector<Vertex> vertices = buildShape(gShape);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                     vertices.data(), GL_STATIC_DRAW);

        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<void*>(offsetof(Vertex, x)));
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<void*>(offsetof(Vertex, r)));
        glEnableVertexAttribArray(1);

        Shape uploadedShape = gShape;

        std::cout << "Controls:\n"
                  << "  1 - quadrilateral\n"
                  << "  2 - triangle fan\n"
                  << "  3 - regular pentagon\n"
                  << "  F1 - constant color in fragment shader\n"
                  << "  F2 - flat color through uniform\n"
                  << "  F3 - gradient (color interpolation)\n"
                  << "  Esc - exit\n";

        while (glfwWindowShouldClose(window) == GLFW_FALSE) {
            if (uploadedShape != gShape) {
                vertices = buildShape(gShape);
                glBindBuffer(GL_ARRAY_BUFFER, vbo);
                glBufferData(GL_ARRAY_BUFFER,
                             static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                             vertices.data(), GL_STATIC_DRAW);
                uploadedShape = gShape;
            }

            int framebufferWidth = 0;
            int framebufferHeight = 0;
            glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
            framebufferSizeCallback(window, framebufferWidth, framebufferHeight);

            glClearColor(0.075f, 0.085f, 0.12f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);

            glUseProgram(program);
            glUniform1i(colorModeLocation, static_cast<int>(gColorMode));
            glUniform4f(uniformColorLocation, 0.18f, 0.62f, 0.92f, 1.0f);

            glBindVertexArray(vao);
            // All figures are represented as triangles, so the vertex count
            // changes with the selected figure (6, 36, or 15 vertices).
            glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size()));

            glfwSwapBuffers(window);
            glfwPollEvents();
        }

        glDeleteBuffers(1, &vbo);
        glDeleteVertexArrays(1, &vao);
        glDeleteProgram(program);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
