#pragma once

#include "gameplay/player.h"
#include "renderer/frame/viewRenderer.h"
#include <glm/glm.hpp>

class ShadowPass {
public:
    ShadowPass(Registry& registry, const Player& player, const ViewRenderer& viewRenderer) : registry(registry), player(player), viewRenderer(viewRenderer) {}

    void execute(const FrameContext& ctx) const;

private:
    Registry&           registry;
    const Player&       player;
    const ViewRenderer& viewRenderer;
};