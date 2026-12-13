#pragma once

#include <glm/glm.hpp>

#include "RenderData.h"

class Registry;

class RenderCollector {
public:
    explicit RenderCollector(Registry& registry) : registry(registry) {}

    void collect(FrameContext& ctx) const;

private:
    Registry& registry;
    
    void addLight(FrameContext& ctx, int e, const glm::vec3& worldPos) const;

    void collectRenderItems(FrameContext& ctx) const;
    void collectPointLights(FrameContext& ctx) const; 
};