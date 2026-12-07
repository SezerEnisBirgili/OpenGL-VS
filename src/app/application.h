#pragma once

#include <memory>

#include "app/engine.h"
#include "app/scene.h"
#include "ui/menu.h"

struct GLFWwindow;

class Application {
public:
    Application() = default;
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    bool init();
    bool running() const;
    void frame();

private:
    GLFWwindow* window = nullptr;
    ImguiMenu ui;
    std::unique_ptr<Engine> engine;   // heap so it can be destroyed before the GL context
    SceneHandles scene;

    float deltaTime = 0.0f;
    float lastFrame = 0.0f;
};