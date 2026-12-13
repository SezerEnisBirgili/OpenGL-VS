#pragma once

#include "ecs/components.h"
#include "postProcessor.h"

class PostFxPass
{
public:
    PostFxPass(PostProcessor& postProcessor, const FrameBufferData& fb, FrameBufferData& ping, FrameBufferData& pong)
        : postProcessor(postProcessor), framebuffer(fb), ping(ping), pong(pong) {}

    const FrameBufferData& execute() const;

private:
    std::vector<PostProcessEffect> activeEffects() const;

    PostProcessor&         postProcessor;
    const FrameBufferData& framebuffer;
    FrameBufferData&       ping;
    FrameBufferData&       pong;
};