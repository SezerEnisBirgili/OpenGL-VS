#include "viewRenderer.h"

#include "meshDrawer.h"
#include "materialBinder.h"

#include "core/settings.h"

#include "diagnostics/log.h"

#include "renderer/gl/mesh.h"
#include "renderer/gl/renderState.h"
#include "renderer/gl/shader.h"

#include "ecs/registry.h"

#include <algorithm>
#include <glm/gtx/norm.hpp>
#include <glad/glad.h>
#include <core/paths.h>

ViewRenderer::ViewRenderer(Registry& registry, MaterialBinder& binder, MeshDrawer& drawer, SkyBox& skybox, int depth) : registry(registry), binder(binder), drawer(drawer), skybox(skybox), depthShaderId(depth) {}

void ViewRenderer::renderView(const ViewParams& params, const FrameContext& ctx) const
{
    beginView(params);

    drawOpaque(params, ctx);

    drawMasked(params, ctx);

    drawReflective(params, ctx);

    // mirror surfaces: main view only
    if (params.drawMirrors)
        drawMirrors(params, ctx);

    drawSkyBox(params, ctx);

    // transparent objects should be last for render order to be maintained
    drawTransparent(params, ctx);

    endView(params);
}

void ViewRenderer::beginView(const ViewParams& params) const
{
    int fbo = params.fbo;
    glm::vec4 scissor = params.scissor;
    bool mirrored = params.mirrored;

    renderState.setDefaultState();
    renderState.setMirrorState(mirrored);
    renderState.setDebugState(debugSettings.cullFace, debugSettings.wireframe);

    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, engineSettings.screenWidth, engineSettings.screenHeight);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    // scissor  clears and draws only affect this rectangle of pixels. A zero width or height means whole screen
    if (scissor.z > 0.0f && scissor.w > 0.0f)
    {
        glEnable(GL_SCISSOR_TEST);
        glScissor(static_cast<int>(scissor.x), static_cast<int>(scissor.y), static_cast<int>(scissor.z), static_cast<int>(scissor.w));
    }
}

void ViewRenderer::endView(const ViewParams& params) const
{
    renderState.setDefaultState();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void ViewRenderer::drawOpaque(const ViewParams& params, const FrameContext& ctx) const
{
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    Log::warnOnce("opaque-empty", ctx.opaque.empty(), "RenderSystem", "Opaque list is empty");

    drawItems(ctx.opaque, params, ctx);

    renderInstanced(ctx.opaqueBlocks, params, ctx);
}

void ViewRenderer::drawTransparent(const ViewParams& params, const FrameContext& ctx) const
{
    // sort a copy: ctx is const and the list is shared with other views
    // add transparent blocks to the copy
    std::vector<RenderItem> transparent = ctx.transparent;
    transparent.insert(transparent.end(), ctx.transparentBlocks.begin(), ctx.transparentBlocks.end());
    const glm::vec3 viewPos = params.viewPos;

    std::sort(transparent.begin(), transparent.end(), [&](const RenderItem& a, const RenderItem& b) {
        return glm::distance2(viewPos, glm::vec3(a.model[3])) > glm::distance2(viewPos, glm::vec3(b.model[3]));
        });

    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    drawItems(transparent, params, ctx);

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void ViewRenderer::drawMasked(const ViewParams& params, const FrameContext& ctx) const
{
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);

    // draw only depths, alpha pixels are discarded
    drawItems(ctx.masked, params, ctx, depthShaderId);

    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_FALSE);
    glDepthFunc(GL_EQUAL);
       
    // re-draw with default shader skipping discarded frags
    // can use early depth testing now
    drawItems(ctx.masked, params, ctx);

    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
}

void ViewRenderer::drawMirrors(const ViewParams& params, const FrameContext& ctx) const
{
    drawItems(ctx.mirrors, params, ctx);
}

void ViewRenderer::drawItems(const std::vector<RenderItem>& items, const ViewParams& params, const FrameContext& ctx, int depthShaderId) const
{
    for (const auto& item : items)
        render(item, params, ctx, depthShaderId);
}

void ViewRenderer::render(const RenderItem& item, const ViewParams& params, const FrameContext& ctx, int shaderId) const
{
    const int e = item.e;
    const Shader& shader = shaderId ? registry.getShaderWithId(shaderId) : registry.getShader(e);
    const Mesh& mesh = registry.getMesh(e);
    const MaterialComponent& mat = registry.materials.at(e);

    binder.bindView(shader, params, ctx);
    binder.bindObject(shader, mat, item.model);

    // masked materials that simple square meshes (leaves, fences) are cut if cullFace is set true
    renderState.setDebugState(debugSettings.cullFace, debugSettings.wireframe);

    drawer.draw(mesh);
}

void ViewRenderer::renderInstanced(const std::vector<InstancedRenderItem>& items, const ViewParams& params, const FrameContext& ctx) const
{
    for (const InstancedRenderItem& batch : items) {
        if (batch.positions.empty()) {
            Log::warn("RenderSystem", "Skipping empty batch e={}", batch.e);
            continue;
        }

        const int e = batch.e;
        const Shader& shader = registry.getShaderWithId(batch.shaderId);
        const Mesh& mesh = registry.getMesh(e);
        const MaterialComponent& mat = registry.materials.at(e);

        binder.bindView(shader, params, ctx);
        binder.bindObject(shader, mat, glm::mat4(1.0f));

        // masked materials that simple square meshes (leaves, fences) are cut if cullFace is set true
        renderState.setDebugState(debugSettings.cullFace, debugSettings.wireframe);

        drawer.uploadInstancePositions(mesh, batch.positions);
        drawer.drawInstanced(mesh, (int)batch.positions.size());
    }
}

void ViewRenderer::drawSkyBox(const ViewParams& params, const FrameContext& ctx) const 
{
    skybox.applySkyBox(params);
}

void ViewRenderer::drawReflective(const ViewParams& params, const FrameContext& ctx) const
{
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    Log::warnOnce("reflective-empty", ctx.reflective.empty(), "RenderSystem", "Reflective list is empty");

    drawItems(ctx.reflective, params, ctx);
}