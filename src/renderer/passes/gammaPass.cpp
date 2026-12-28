#include "gammaPass.h"

GammaPass::GammaPass(PostProcessor& postProcessor) : postProcessor(postProcessor) {}

void GammaPass::execute(const FrameBufferData& src) const
{
    const Shader& shader = postProcessor.getShader(PostProcessEffect::Gamma);

    shader.use();
    shader.setFloat("gammaOffset", engineSettings.gammaOffset);

    postProcessor.apply(src, defaultFrameBuffer, PostProcessEffect::Gamma);
}