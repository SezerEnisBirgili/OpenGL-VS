#pragma once

#include "entities/player.h"
#include "renderer/RenderSystem.h"
#include "core/input.h"
#include "renderer/cameraSystem.h"

class Engine {
public:
    Engine() : renderSystem(registry), inputManager(registry, player) {}

    Registry& getRegistry() { return registry; }
    Player&   getPlayer()   { return player; }
    InputManager& getInputManager() { return inputManager; }
    CameraSystem& getCameraSystem() { return cameraSystem; }

    void update(float time, float dt) {
        transformSystem(registry);
        scriptSystem(registry, time, dt);
    }

    void render() { renderSystem.renderFrame(); }

private:
    ///-REQUIRED-/////////
    Registry     registry;
    Player       player;
    //////////////////////
    RenderSystem renderSystem;
    CameraSystem cameraSystem;
    InputManager inputManager;
};