#pragma once


#include "app/input.h"
#include "ecs/registry.h"
#include "gameplay/player.h"
#include "renderer/frame/mainRenderer.h"

class Engine {
public:
    Engine() : mainRenderer(registry, player), inputManager(registry, player) {}

    Registry& getRegistry() { return registry; }
    Player&   getPlayer()   { return player; }
    InputManager& getInputManager() { return inputManager; }

    void update(float time, float dt) {
        transformSystem(registry);
        scriptSystem(registry, time, dt);
    }

    void render() { mainRenderer.renderFrame(); }

private:
    ///-REQUIRED-/////////
    Registry     registry;
    Player       player;
    //////////////////////
    MainRenderer mainRenderer;
    InputManager inputManager;
};