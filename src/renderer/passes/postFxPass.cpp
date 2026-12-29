#include "postFxPass.h"

#include "core/settings.h"

// PostFxPass.cpp
const FrameBufferData& PostFxPass::execute() const
{
    const std::vector<PostProcessEffect> effects = activeEffects();

    const FrameBufferData* src   = &framebuffer;
    FrameBufferData*       dst   = &ping;
    FrameBufferData*       other = &pong;

    for (PostProcessEffect effect : effects) {
        postProcessor.apply(*src, *dst, effect);
        src = dst;
        std::swap(dst, other);
    }

    return *src;
}

std::vector<PostProcessEffect> PostFxPass::activeEffects() const
{
    std::vector<PostProcessEffect> effects;

    if (engineSettings.enableGreyscale)         effects.push_back(PostProcessEffect::GREYSCALE);
    if (engineSettings.enableSharpen)           effects.push_back(PostProcessEffect::SHARPEN);
    if (engineSettings.enableInverse)           effects.push_back(PostProcessEffect::INVERSE);
    if (engineSettings.enableGammaCorrection)   effects.push_back(PostProcessEffect::GAMMA);

    return effects;
}