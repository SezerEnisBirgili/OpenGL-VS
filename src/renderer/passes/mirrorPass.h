#pragma once

#include "gameplay/player.h"
#include "renderer/frame/viewRenderer.h"
#include <glm/glm.hpp>

class MirrorPass {
public:
    MirrorPass(Registry& registry, const Player& player, const ViewRenderer& viewRenderer) : registry(registry), player(player), viewRenderer(viewRenderer) {}

    void execute(const FrameContext& ctx) const;

private:
    bool buildMirrorView(int mirrorEntity, unsigned int mirrorFbo, const FrameContext& ctx, ViewParams& out) const;
    glm::mat4 reflectionMatrix(const glm::vec3& P, const glm::vec3& N) const;

    glm::vec2 worldToScreen(const glm::mat4& view, const glm::vec3& worldPos, const glm::mat4& proj) const;
    glm::vec4 getScreenRect(const glm::mat4& view, const glm::mat4& model, const glm::mat4& proj, int pad = 2) const;

    Registry&           registry;
    const Player&       player;
    const ViewRenderer& viewRenderer;
};