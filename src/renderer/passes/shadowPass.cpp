#include "shadowPass.h"
#include "renderer/frame/RenderData.h"

void ShadowPass::execute(const FrameContext& ctx) const
{
    ViewParams params;

    viewRenderer.renderView(params, ctx);
}