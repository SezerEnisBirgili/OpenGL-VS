#pragma once

#include "ecs/components.h"
#include "meshDrawer.h"
#include "materialBinder.h"
#include "renderCollector.h"
#include "skyBox.h"
#include "viewRenderer.h"

#include "gameplay/player.h"

#include "renderer/gl/renderState.h"

#include "renderer/passes/mirrorPass.h"
#include "renderer/passes/outlinePass.h"
#include "renderer/passes/postFxPass.h"
#include "renderer/passes/postProcessor.h"
#include "renderer/passes/scenePass.h"
#include "renderder/passes/gammaPass.h"

class Registry;

class MainRenderer
{
public:
    MainRenderer(Registry& registry, Player& player);

    void renderFrame();

private:
    void present(const FrameBufferData& fb) const;
    void blitFrameBuffer(const FrameBufferData& src, GLuint dstFbo) const;
    void copyFrameBuffer(const FrameBufferData& src, FrameBufferData& dst) const;
    void presentToScreen(const FrameBufferData& src) const;

    Player& player;

    // Reuses lit.vert so the depth pre-pass produces the same depth as the lit pass
    int depthShaderId = 0;

    // framebuffers owned here
    FrameBufferData mainFrameBuffer;
    FrameBufferData postFxFrameBuffer;
    FrameBufferData pingFrameBuffer;
    FrameBufferData pongFrameBuffer;

    // services
    RenderState    renderState;
    MeshDrawer     drawer;
    MaterialBinder binder;
    SkyBox         skyBox;
    PostProcessor  postProcessor;

    ViewRenderer   viewRenderer;


    // frame stages. 
    // Declaration order is the dependency order.
    RenderCollector collector;
    MirrorPass      mirrors;
    ScenePass       scene;
    OutlinePass     outline;
    PostFxPass      postFx;
    GammaPass       gamma;

};