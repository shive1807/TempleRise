#pragma once

#include <string>

#define GLFW_INCLUDE_GLCOREARB
#include <GLFW/glfw3.h>

#include "engine/FrameTimer.hpp"
#include "engine/World.hpp"

namespace engine {

struct AppConfig {
    std::string name = "TempleRise";
    int windowWidth = 1280;
    int windowHeight = 720;
    int targetFps = 60;
};

class Application {
public:
    explicit Application(AppConfig config);
    ~Application();
    bool initialize();
    void run();

private:
    static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
    bool initializeScene();
    void shutdownScene();
    void onKeyPressed(int key);
    void update(double dtSeconds);
    void render();

    AppConfig m_config;
    FrameTimer m_timer;
    World m_world;
    GLFWwindow* m_window = nullptr;
    bool m_isRunning = false;
    float m_cubeRotationRadians = 0.0F;
    unsigned int m_shaderProgram = 0;
    unsigned int m_cubeVao = 0;
    unsigned int m_cubeVbo = 0;
    int m_frame = 0;
};

}  // namespace engine
