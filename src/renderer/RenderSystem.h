#pragma once

#include "renderer/scene.h"
#include "renderer/renderer.h"
#include "renderer/registry.h"

#include <memory>
#include <unordered_map>

class RenderSystem {
private:
    Registry& registry;
    Renderer& renderer;

    Scene* activeScene = nullptr;
    std::unordered_map<std::string, std::unique_ptr<Scene>> scenes;

public:
    int setActiveScene(std::string sceneName) 
    {
        auto it = scenes.find(sceneName);
        if (it != scenes.end()) {
            activeScene = it->second.get(); 
            return 1;
        } 
        else {
            return 0;
        }
    }

    int addScene(const std::string& sceneName, std::unique_ptr<Scene> scene) 
    {
        if (!scene) return 0;
        auto [it, inserted] = scenes.emplace(sceneName, std::move(scene));
        return inserted ? 1 : 0;
    }

    void draw() {
        if (!activeScene) return;
        renderer.setScene(*activeScene);
        renderer.draw(); 
    }

    RenderSystem(Registry& r, Renderer& rend) : registry(r), renderer(rend) {}
};