#include "outlinePass.h"

#include "core/settings.h"
#include "renderer/gl/renderState.h"
#include "renderer/gl/shader.h"

#include <glm/gtc/matrix_transform.hpp>

void OutlinePass::execute(const FrameContext& ctx) const
{
    if (!player.getHasSelectedBlock()) return;

    const glm::mat4 view = player.getCamera().GetViewMatrix();
    const glm::mat4 proj = engineSettings.getProjectionMatrix();
    const glm::vec3 selectedPos = player.getSelectedBlockPos();

    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer.fbo);

    for (const auto& [e, worldComp] : registry.worlds) {

        // the entity has no shader of its own, so use the ids on the world component
        const Shader& outlineShader = registry.getOutlineShaderWithId(worldComp.outlineShaderId);
        const Shader& shader        = registry.getShaderWithId(worldComp.shaderId);
        const World&  world         = registry.getWorldWithId(worldComp.worldId);

        const int selectedBlock = world.getBlock(selectedPos);
        if (!selectedBlock) continue;   // nothing at this position

        const Mesh& mesh = registry.getMeshWithId(registry.getMeshId(selectedBlock));

        const glm::mat4 targetModel  = glm::translate(glm::mat4(1.0f), blockCenter(selectedPos));
        const glm::mat4 outlineModel = glm::scale(targetModel, glm::vec3(1.05f));

        // draw on normal mesh
        renderState.beginOutlineMask();

        shader.use();
        shader.setMat4("view", view);
        shader.setMat4("projection", proj);
        shader.setMat4("model", targetModel);
        drawer.draw(mesh);

        renderState.beginOutlineDraw();

        // make oversized draw of mesh
        // stencil only writes parts NOT on the mesh
        outlineShader.use();
        outlineShader.setMat4("view", view);
        outlineShader.setMat4("projection", proj);
        outlineShader.setMat4("model", outlineModel);
        outlineShader.setVec3("outlineColor", world.getOutlineColor());
        drawer.draw(mesh);

        renderState.setDefaultState();
    }
}