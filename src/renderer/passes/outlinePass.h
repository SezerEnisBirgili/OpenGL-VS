#pragma once

#include "ecs/registry.h"
#include "gameplay/player.h"
#include "renderer/frame/meshDrawer.h"

class OutlinePass
{
public:
    OutlinePass(Registry& registry, const Player& player, const FrameBufferData& fb, const MeshDrawer& drawer)
        : registry(registry), player(player), framebuffer(fb), drawer(drawer) {}

    void execute(const FrameContext& ctx) const;

private:
    Registry&              registry;
    const Player&          player;
    const FrameBufferData& framebuffer;
    const MeshDrawer&      drawer;
};