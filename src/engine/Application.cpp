#include "engine/Application.hpp"

#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <thread>
#include <utility>

namespace engine {
namespace {

struct Mat4 {
    std::array<float, 16> m{};
};

Mat4 identity() {
    Mat4 out{};
    out.m[0] = 1.0F;
    out.m[5] = 1.0F;
    out.m[10] = 1.0F;
    out.m[15] = 1.0F;
    return out;
}

Mat4 multiply(const Mat4& a, const Mat4& b) {
    Mat4 out{};
    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 4; ++row) {
            out.m[col * 4 + row] =
                a.m[0 * 4 + row] * b.m[col * 4 + 0] +
                a.m[1 * 4 + row] * b.m[col * 4 + 1] +
                a.m[2 * 4 + row] * b.m[col * 4 + 2] +
                a.m[3 * 4 + row] * b.m[col * 4 + 3];
        }
    }
    return out;
}

Mat4 perspective(const float fovYRadians, const float aspect, const float nearZ, const float farZ) {
    const float f = 1.0F / std::tan(fovYRadians * 0.5F);
    Mat4 out{};
    out.m[0] = f / aspect;
    out.m[5] = f;
    out.m[10] = (farZ + nearZ) / (nearZ - farZ);
    out.m[11] = -1.0F;
    out.m[14] = (2.0F * farZ * nearZ) / (nearZ - farZ);
    return out;
}

Mat4 translation(const float x, const float y, const float z) {
    Mat4 out = identity();
    out.m[12] = x;
    out.m[13] = y;
    out.m[14] = z;
    return out;
}

Mat4 rotationY(const float angleRadians) {
    Mat4 out = identity();
    const float c = std::cos(angleRadians);
    const float s = std::sin(angleRadians);
    out.m[0] = c;
    out.m[2] = -s;
    out.m[8] = s;
    out.m[10] = c;
    return out;
}

unsigned int compileShader(const unsigned int type, const char* source) {
    const unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    int compiled = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled == GL_FALSE) {
        int logLength = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
        std::string log(static_cast<size_t>(logLength), '\0');
        glGetShaderInfoLog(shader, logLength, nullptr, log.data());
        std::cerr << "Shader compilation failed:\n" << log << "\n";
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

unsigned int createProgram(const char* vertexSource, const char* fragmentSource) {
    const unsigned int vertexShader = compileShader(GL_VERTEX_SHADER, vertexSource);
    const unsigned int fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentSource);
    if (vertexShader == 0 || fragmentShader == 0) {
        if (vertexShader != 0) {
            glDeleteShader(vertexShader);
        }
        if (fragmentShader != 0) {
            glDeleteShader(fragmentShader);
        }
        return 0;
    }

    const unsigned int program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    int linked = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked == GL_FALSE) {
        int logLength = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
        std::string log(static_cast<size_t>(logLength), '\0');
        glGetProgramInfoLog(program, logLength, nullptr, log.data());
        std::cerr << "Program link failed:\n" << log << "\n";
        glDeleteProgram(program);
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return 0;
    }

    glDetachShader(program, vertexShader);
    glDetachShader(program, fragmentShader);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    return program;
}

}  // namespace

Application::Application(AppConfig config)
    : m_config(std::move(config)) {}

Application::~Application() {
    shutdownScene();
    if (m_window != nullptr) {
        glfwDestroyWindow(m_window);
        m_window = nullptr;
    }
    glfwTerminate();
}

bool Application::initialize() {
    if (glfwInit() == GLFW_FALSE) {
        std::cerr << "Failed to initialize GLFW.\n";
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif

    m_window = glfwCreateWindow(
        m_config.windowWidth,
        m_config.windowHeight,
        m_config.name.c_str(),
        nullptr,
        nullptr
    );

    if (m_window == nullptr) {
        std::cerr << "Failed to create GLFW window.\n";
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(m_window);
    glfwSwapInterval(1);
    glfwSetWindowUserPointer(m_window, this);
    glfwSetKeyCallback(m_window, &Application::keyCallback);

    if (!initializeScene()) {
        std::cerr << "Failed to initialize 3D scene resources.\n";
        return false;
    }

    m_isRunning = true;
    return true;
}

void Application::run() {
    const double frameBudget = 1.0 / static_cast<double>(m_config.targetFps);

    while (m_isRunning && m_window != nullptr && glfwWindowShouldClose(m_window) == GLFW_FALSE) {
        const auto frameStart = std::chrono::steady_clock::now();
        const double dt = m_timer.deltaSeconds();

        glfwPollEvents();
        update(dt);
        render();
        glfwSwapBuffers(m_window);
        ++m_frame;

        const std::chrono::duration<double> frameElapsed =
            std::chrono::steady_clock::now() - frameStart;
        if (frameElapsed.count() < frameBudget) {
            const auto sleepFor = std::chrono::duration<double>(frameBudget - frameElapsed.count());
            std::this_thread::sleep_for(sleepFor);
        }
    }
}

bool Application::initializeScene() {
    static constexpr const char* kVertexShader = R"(
#version 330 core
layout (location = 0) in vec3 aPosition;
layout (location = 1) in vec3 aColor;

uniform mat4 uMvp;
out vec3 vColor;

void main() {
    gl_Position = uMvp * vec4(aPosition, 1.0);
    vColor = aColor;
}
)";

    static constexpr const char* kFragmentShader = R"(
#version 330 core
in vec3 vColor;
out vec4 fragColor;

void main() {
    fragColor = vec4(vColor, 1.0);
}
)";

    m_shaderProgram = createProgram(kVertexShader, kFragmentShader);
    if (m_shaderProgram == 0) {
        return false;
    }

    // 36 vertices (12 triangles) for a colored cube.
    static constexpr float cubeVertices[] = {
        // Front face
        -0.5F, -0.5F,  0.5F, 1.0F, 0.2F, 0.2F,  0.5F, -0.5F,  0.5F, 1.0F, 0.2F, 0.2F,  0.5F,  0.5F,  0.5F, 1.0F, 0.2F, 0.2F,
        -0.5F, -0.5F,  0.5F, 1.0F, 0.2F, 0.2F,  0.5F,  0.5F,  0.5F, 1.0F, 0.2F, 0.2F, -0.5F,  0.5F,  0.5F, 1.0F, 0.2F, 0.2F,
        // Back face
        -0.5F, -0.5F, -0.5F, 0.2F, 1.0F, 0.2F, -0.5F,  0.5F, -0.5F, 0.2F, 1.0F, 0.2F,  0.5F,  0.5F, -0.5F, 0.2F, 1.0F, 0.2F,
        -0.5F, -0.5F, -0.5F, 0.2F, 1.0F, 0.2F,  0.5F,  0.5F, -0.5F, 0.2F, 1.0F, 0.2F,  0.5F, -0.5F, -0.5F, 0.2F, 1.0F, 0.2F,
        // Left face
        -0.5F, -0.5F, -0.5F, 0.2F, 0.2F, 1.0F, -0.5F, -0.5F,  0.5F, 0.2F, 0.2F, 1.0F, -0.5F,  0.5F,  0.5F, 0.2F, 0.2F, 1.0F,
        -0.5F, -0.5F, -0.5F, 0.2F, 0.2F, 1.0F, -0.5F,  0.5F,  0.5F, 0.2F, 0.2F, 1.0F, -0.5F,  0.5F, -0.5F, 0.2F, 0.2F, 1.0F,
        // Right face
         0.5F, -0.5F, -0.5F, 1.0F, 1.0F, 0.2F,  0.5F,  0.5F, -0.5F, 1.0F, 1.0F, 0.2F,  0.5F,  0.5F,  0.5F, 1.0F, 1.0F, 0.2F,
         0.5F, -0.5F, -0.5F, 1.0F, 1.0F, 0.2F,  0.5F,  0.5F,  0.5F, 1.0F, 1.0F, 0.2F,  0.5F, -0.5F,  0.5F, 1.0F, 1.0F, 0.2F,
        // Top face
        -0.5F,  0.5F, -0.5F, 1.0F, 0.4F, 1.0F, -0.5F,  0.5F,  0.5F, 1.0F, 0.4F, 1.0F,  0.5F,  0.5F,  0.5F, 1.0F, 0.4F, 1.0F,
        -0.5F,  0.5F, -0.5F, 1.0F, 0.4F, 1.0F,  0.5F,  0.5F,  0.5F, 1.0F, 0.4F, 1.0F,  0.5F,  0.5F, -0.5F, 1.0F, 0.4F, 1.0F,
        // Bottom face
        -0.5F, -0.5F, -0.5F, 0.2F, 1.0F, 1.0F,  0.5F, -0.5F, -0.5F, 0.2F, 1.0F, 1.0F,  0.5F, -0.5F,  0.5F, 0.2F, 1.0F, 1.0F,
        -0.5F, -0.5F, -0.5F, 0.2F, 1.0F, 1.0F,  0.5F, -0.5F,  0.5F, 0.2F, 1.0F, 1.0F, -0.5F, -0.5F,  0.5F, 0.2F, 1.0F, 1.0F
    };

    glGenVertexArrays(1, &m_cubeVao);
    glGenBuffers(1, &m_cubeVbo);
    if (m_cubeVao == 0 || m_cubeVbo == 0) {
        return false;
    }

    glBindVertexArray(m_cubeVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_cubeVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVertices), cubeVertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), reinterpret_cast<void*>(3 * sizeof(float))
    );
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    glEnable(GL_DEPTH_TEST);
    return true;
}

void Application::shutdownScene() {
    if (m_cubeVbo != 0) {
        glDeleteBuffers(1, &m_cubeVbo);
        m_cubeVbo = 0;
    }
    if (m_cubeVao != 0) {
        glDeleteVertexArrays(1, &m_cubeVao);
        m_cubeVao = 0;
    }
    if (m_shaderProgram != 0) {
        glDeleteProgram(m_shaderProgram);
        m_shaderProgram = 0;
    }
}

void Application::keyCallback(GLFWwindow* window, int key, int, int action, int) {
    if (action != GLFW_PRESS) {
        return;
    }

    auto* app = static_cast<Application*>(glfwGetWindowUserPointer(window));
    if (app != nullptr) {
        app->onKeyPressed(key);
    }
}

void Application::onKeyPressed(const int key) {
    if (key == GLFW_KEY_ESCAPE) {
        m_isRunning = false;
        if (m_window != nullptr) {
            glfwSetWindowShouldClose(m_window, GLFW_TRUE);
        }
        return;
    }

    // Basic combat input map.
    if (key == GLFW_KEY_J) {
        m_world.combat().queueLightAttack(1);
    } else if (key == GLFW_KEY_K) {
        m_world.combat().queueHeavyAttack(1);
    } else if (key == GLFW_KEY_SPACE) {
        m_world.combat().queueDodge(1);
    }
}

void Application::update(const double dtSeconds) {
    m_cubeRotationRadians += static_cast<float>(dtSeconds) * 0.85F;
    m_world.update(dtSeconds);
}

void Application::render() {
    int framebufferWidth = 0;
    int framebufferHeight = 0;
    glfwGetFramebufferSize(m_window, &framebufferWidth, &framebufferHeight);
    if (framebufferHeight == 0) {
        return;
    }

    glViewport(0, 0, framebufferWidth, framebufferHeight);
    glClearColor(0.06F, 0.07F, 0.12F, 1.0F);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const float aspect = static_cast<float>(framebufferWidth) / static_cast<float>(framebufferHeight);
    const Mat4 proj = perspective(1.0471976F, aspect, 0.1F, 100.0F);
    const Mat4 view = translation(0.0F, 0.0F, -3.0F);
    const Mat4 model = rotationY(m_cubeRotationRadians);
    const Mat4 mvp = multiply(proj, multiply(view, model));

    glUseProgram(m_shaderProgram);
    const int mvpLocation = glGetUniformLocation(m_shaderProgram, "uMvp");
    glUniformMatrix4fv(mvpLocation, 1, GL_FALSE, mvp.m.data());
    glBindVertexArray(m_cubeVao);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);

    if (m_frame % 120 == 0) {
        std::cout << "[Frame " << m_frame << "] Running (" << m_config.targetFps
                  << " FPS target). Showing rotating cube. Esc quits.\n";
    }
}

}  // namespace engine
