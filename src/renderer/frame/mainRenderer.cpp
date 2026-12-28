#include "mainRenderer.h"

#include "core/settings.h"
#include "renderer/gl/frameBuffer.h"
#include <core/paths.h>


MainRenderer::MainRenderer(Registry& registry, Player& player)
    : player(player),
    depthShaderId(registry.registerShader(paths::SHADER_DIR + "lit.vert", paths::SHADER_DIR + "depth.frag")),
    mainFrameBuffer(createFrameBufferMSAA()),
    postFxFrameBuffer(createFrameBuffer()),
    pingFrameBuffer(createFrameBuffer()),
    pongFrameBuffer(createFrameBuffer()),
    renderState(),
    drawer(),
    binder(registry),
    skyBox(registry, drawer, binder),
    postProcessor(registry),
    viewRenderer(registry, binder, drawer, skyBox, depthShaderId),
    collector(registry),
    mirrors(registry, player, viewRenderer),
    scene(player, mainFrameBuffer, viewRenderer),
    outline(registry, player, mainFrameBuffer, drawer),
    postFx(postProcessor, postFxFrameBuffer, pingFrameBuffer, pongFrameBuffer),
    gamma(){}


void MainRenderer::renderFrame()
{
    // info available for the entire frame
    // etc. meshes, lights, instanced meshes
    FrameContext ctx{};

    collector.collect(ctx);

    // uses MSAA x4
    mirrors.execute(ctx);

    // default to nomal framebuffer if disabled
    renderState.setMSAA(engineSettings.msaaEnabled);

    scene.execute(ctx);
    outline.execute(ctx);
    
    // Resolve MSAA samples into a standard 2D texture for post-processing
    copyFrameBuffer(mainFrameBuffer, postFxFrameBuffer);

    // postFx returns a temp framebuffer to execute final function
    present(postFx.execute());
}

void MainRenderer::blitFrameBuffer(const FrameBufferData& src, GLuint dstFbo) const
{
    const int w = engineSettings.screenWidth;
    const int h = engineSettings.screenHeight;

    glBindFramebuffer(GL_READ_FRAMEBUFFER, src.fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, dstFbo);
    glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void MainRenderer::copyFrameBuffer(const FrameBufferData& src, FrameBufferData& dst) const
{
    blitFrameBuffer(src, dst.fbo);
}

void MainRenderer::present(const FrameBufferData& fb) const
{
    blitFrameBuffer(fb, 0);
}