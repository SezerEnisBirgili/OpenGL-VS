#pragma once

#include "ecs/components.h"
#include "renderer/frame/RenderData.h"

class Player;
class ViewRenderer;

class ScenePass
{
public:
    ScenePass(const Player& player, const FrameBufferData& fb, const ViewRenderer& viewRenderer) : player(player), framebuffer(fb), viewRenderer(viewRenderer) {}

    void execute(const FrameContext& ctx) const;

private:
    const Player&       player;
    const FrameBufferData& framebuffer;
    const ViewRenderer& viewRenderer;
};