#include "mainRenderer.h"

#include "core/settings.h"
#include "renderer/gl/frameBuffer.h"
#include <core/paths.h>


MainRenderer::MainRenderer(Registry& registry, Player& player)
    : player(player),
    depthShaderId(registry.registerShader(paths::SHADER_DIR + "lit.vert", paths::SHADER_DIR + "depth.frag")),
    mainFrameBuffer(createFrameBuffer()),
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
    postFx(postProcessor, mainFrameBuffer, pingFrameBuffer, pongFrameBuffer) {}


void MainRenderer::renderFrame()
{
    // info available for the entire frame
    // etc. meshes, lights, instanced meshes
    FrameContext ctx{};

    collector.collect(ctx);

    mirrors.execute(ctx);
    scene.execute(ctx);
    outline.execute(ctx);

    // postFx returns a temp framebuffer to execute final function
    present(postFx.execute());
}

void MainRenderer::present(const FrameBufferData& fb) const
{
    const int w = engineSettings.screenWidth;
    const int h = engineSettings.screenHeight;

    glBindFramebuffer(GL_READ_FRAMEBUFFER, fb.fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}