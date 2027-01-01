#pragma once

#include <glm/glm.hpp>

#include "RenderData.h"

class Registry;
struct PointLightComponent;
struct DirLightComponent;

class RenderCollector {
public:
    explicit RenderCollector(const Registry& registry) : registry(registry) {}

    void collect(FrameContext& ctx) const;

private:
    const Registry& registry;

    void clearContext(FrameContext& ctx) const;
    void collectRenderItems(FrameContext& ctx) const;

    void collectRenderEntities(FrameContext& ctx) const;
    void collectRenderEntity(FrameContext& ctx, int e) const;

    void collectPointLight(FrameContext& ctx, const PointLightComponent& pl, const glm::vec3& worldPos) const;

    void collectDirLights(FrameContext& ctx) const;
    void collectDirLight(FrameContext& ctx, const DirLightComponent& dirlightComp) const;

    void collectRenderWorlds(FrameContext& ctx) const;
    void collectRenderWorld(FrameContext& ctx, int e) const;
};
