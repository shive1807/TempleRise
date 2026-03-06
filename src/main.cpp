#include "engine/Application.hpp"

int main() {
    engine::AppConfig config;
    config.name = "TempleRise Engine Prototype";
    config.windowWidth = 1280;
    config.windowHeight = 720;
    config.targetFps = 60;

    engine::Application app(config);
    if (!app.initialize()) {
        return 1;
    }
    app.run();
    return 0;
}
