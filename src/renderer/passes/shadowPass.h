#pragma once

#include "renderer/frame/meshDrawer.h"
#include "renderer/frame/viewRenderer.h"
#include "core/settings.h"
#include <glm/glm.hpp>

struct ShadowMap {
    GLuint fbo = 0;
    GLuint depthTexture = 0;
};

class ShadowPass {
public:
    ShadowPass(Registry& registry, const MeshDrawer& drawer, const ViewRenderer& viewRenderer);
 
    void execute(const FrameContext& ctx) const;

private:
    ShadowMap createShadowMap() const;
    void bindShadowMap(const ShadowMap& target) const;
    glm::mat4 createLightView(const glm::vec3& direction) const;
    void drawList(const Shader& shader, const std::vector<RenderItem>& items) const;
    void shadowDepthDraw(const FrameContext& ctx) const;

    Registry&           registry;
    const ViewRenderer& viewRenderer;
    const MeshDrawer& drawer;

    int depthShaderId;
    const unsigned int SHADOW_WIDTH; 
    const unsigned int SHADOW_HEIGHT;
    std::array<ShadowMap, GlobalLightSettings::MAX_DIR_LIGHTS>   shadowMaps{};
};