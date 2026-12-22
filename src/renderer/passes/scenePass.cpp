#include "scenePass.h"

#include "gameplay/camera.h"
#include "gameplay/player.h"
#include "renderer/frame/viewRenderer.h"


void ScenePass::execute(const FrameContext& ctx) const
{
    const Camera& cam = player.getCamera();

    ViewParams params;
    params.view           = cam.GetViewMatrix();
    params.viewPos        = cam.Position;
    params.fbo            = framebuffer.fbo;
    params.mirrored       = false;
    params.drawMirrors    = true;    // the main view is the only one that draws reflective surfaces

    viewRenderer.renderView(params, ctx);
}