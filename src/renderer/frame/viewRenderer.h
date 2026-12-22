#pragma once

#include "RenderData.h"
#include "skyBox.h"

class Registry;
class MaterialBinder;
class MeshDrawer;
class RenderState;

class ViewRenderer
{
public:
    ViewRenderer(Registry& registry, MaterialBinder& binder, MeshDrawer& drawer, SkyBox& skybox)
        : registry(registry), binder(binder), drawer(drawer), skybox(skybox) {}

    void renderView(const ViewParams& params, const FrameContext& ctx) const;

private:
    Registry&       registry;
    MaterialBinder& binder;
    MeshDrawer&     drawer;
    SkyBox&         skybox;

    void beginView(const ViewParams& params) const;
    void endView(const ViewParams& params) const;

    void drawOpaque(const ViewParams& params, const FrameContext& ctx) const;
    void drawMirrors(const ViewParams& params, const FrameContext& ctx) const;
    void drawTransparent(const ViewParams& params, const FrameContext& ctx) const;
    void drawReflective(const ViewParams& params, const FrameContext& ctx) const;
    void drawSkyBox(const ViewParams& params, const FrameContext& ctx) const;

    void drawItems(const std::vector<RenderItem>& items, const ViewParams& params, const FrameContext& ctx) const;
    void render(const RenderItem& item, const ViewParams& params, const FrameContext& ctx) const;
    void renderInstanced(const std::vector<InstancedRenderItem>& items, const ViewParams& params, const FrameContext& ctx) const;
};