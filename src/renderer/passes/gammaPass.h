#pragma once

#include "renderer/gl/frameBuffer.h"
#include "renderer/postProcessor.h"

class GammaPass {
public:
    GammaPass(PostProcessor& postProcessor);

    void execute(const FrameContext& ctx) const;

private:
    PostProcessor& postProcessor;
    FrameBufferData defaultFrameBuffer{ 0, 0, 0 };
};