#include "RenderSystem.h"
#include "IRenderable.h"
#include "core/settings.h"
#include "entities/GameObject.h"
#include "world/world.h"

#include <algorithm>
#include <unordered_map>
#include <glm/gtc/matrix_transform.hpp>
#define GLM_ENABLE_EXPERIMENTAL   // required for glm/gtx/* headers in GLM 1.0+
#include <glm/gtx/norm.hpp>       // glm::distance2

void RenderSystem::render(const RenderItem renderable, const glm::mat4& view, const glm::vec3& viewPos) {
    int e = renderable.e;

    Shader* shader = reg.getShader(e);
    const glm::mat4& model = renderable.model;
    const MaterialComponent& mat = reg.materials.at(e);

    shader->use();

    shader->setFloat("ambientStrength", lightSettings.ambientStrength);
    shader->setVec3("ambientColor", lightSettings.ambientColor);
    shader->setMat4("model", model);
    shader->setMat4("view", view);
    shader->setMat4("projection", engineSettings.getProjectionMatrix());
    shader->setVec3("viewPos", viewPos);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mat.diffuseTexture);
    shader->setInt("material.diffuse", 0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, mat.specularTexture);
    shader->setInt("material.specular", 1);

    shader->setVec3("material.color", mat.color);
    shader->setFloat("material.shininess", mat.shininess);
    shader->setFloat("material.emissive", mat.emissive);
    shader->setFloat("material.alphaCutoff", mat.alphaCutoff);
    shader->setFloat("material.alpha", mat.alpha);
    shader->setBool("material.isMasked", mat.isMasked);
    shader->setBool("material.isReflective", mat.isReflective);

    shader->setBool("debugFaces", debugSettings.showFaceColors);
    shader->setBool("useClipPlane", clipEnabled);
    shader->setVec4("clipPlane", clipPlane);

    uploadLights(*shader);
    uploadDirLights(reg, *shader, lightSettings.dirLightEnabled);

    if (debugSettings.cullFace && mat.isMasked) glDisable(GL_CULL_FACE);
    drawMesh(reg.getMeshId(e));
    if (debugSettings.cullFace && mat.isMasked) glEnable(GL_CULL_FACE);
}

void RenderSystem::renderInstanced(const std::vector<InstancedRenderItem>& items, int shader, const glm::mat4& view, const glm::vec3& viewPos) {
    for (const InstancedRenderItem& batch : items) {
        if (batch.positions.empty()) {
            std::cout << "[RenderSystem] skipping empty batch e=" << batch.e << std::endl;
            continue;
        }

        Shader* s = shader ? reg.getShaderWithId(shader) : reg.getShader(batch.e);
        Mesh* mesh = reg.getMesh(batch.e);
        const MaterialComponent& mat = reg.materials.at(batch.e);

        s->use();

        s->setFloat("ambientStrength", lightSettings.ambientStrength);
        s->setVec3("ambientColor", lightSettings.ambientColor);
        s->setMat4("model", glm::mat4(1.0f));
        s->setMat4("view", view);
        s->setMat4("projection", engineSettings.getProjectionMatrix());
        s->setVec3("viewPos", viewPos);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, mat.diffuseTexture);
        s->setInt("material.diffuse", 0);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, mat.specularTexture);
        s->setInt("material.specular", 1);

        s->setVec3("material.color", mat.color);
        s->setFloat("material.shininess", mat.shininess);
        s->setFloat("material.emissive", mat.emissive);
        s->setFloat("material.alphaCutoff", mat.alphaCutoff);
        s->setFloat("material.alpha", mat.alpha);
        s->setBool("material.isMasked", mat.isMasked);
        s->setBool("material.isReflective", mat.isReflective);

        s->setBool("debugFaces", debugSettings.showFaceColors);
        s->setBool("useClipPlane", clipEnabled);
        s->setVec4("clipPlane", clipPlane);

        uploadLights(*s);
        uploadDirLights(reg, *s, lightSettings.dirLightEnabled);

        uploadInstancePositions(mesh, batch.positions);
        drawMeshInstanced(mesh, (int)batch.positions.size());
    }
}

void RenderSystem::uploadInstancePositions(Mesh* mesh, const std::vector<glm::vec3>& positions) {
    glBindVertexArray(mesh->VAO);

    glBindBuffer(GL_ARRAY_BUFFER, mesh->instanceVBO);
    glBufferData(GL_ARRAY_BUFFER, positions.size() * sizeof(glm::vec3), positions.data(), GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
    glVertexAttribDivisor(3, 1);

    glBindVertexArray(0);
}

void RenderSystem::drawMesh(int meshId) {

    Mesh* mesh = reg.getMeshWithId(meshId);

    glBindVertexArray(mesh->VAO);
    glDisableVertexAttribArray(3);   // don't let non-instanced draws read leftover aInstancePos
    glDrawElements(GL_TRIANGLES, mesh->indexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void RenderSystem::drawMeshInstanced(Mesh* mesh, int count) {
    glBindVertexArray(mesh->VAO);
    glDrawElementsInstanced(GL_TRIANGLES, mesh->indexCount, GL_UNSIGNED_INT, 0, count);
    glBindVertexArray(0);
}

void RenderSystem::uploadLights(Shader& shader) {
    shader.setBool("pointLightsEnabled", lightSettings.pointLightsEnabled);
    shader.setInt("numPointLights", (int)pointLightsGPU.size());

    for (size_t i = 0; i < pointLightsGPU.size(); i++) {
        const GpuPointLight& light = pointLightsGPU[i];
        std::string base = "pointLights[" + std::to_string(i) + "].";
        shader.setVec3(base + "position", light.position);
        shader.setVec3(base + "color", light.color);
        shader.setFloat(base + "intensity", light.intensity);
        shader.setFloat(base + "constant", light.constant);
        shader.setFloat(base + "linear", light.linear);
        shader.setFloat(base + "quadratic", light.quadratic);
    }
}

void RenderSystem::uploadDirLights(const Registry& reg, Shader& shader, bool enabled) {
    if (!enabled) { shader.setInt("numDirLights", 0); return; }

    shader.setInt("numDirLights", (int)reg.dirLights.size());

    int i = 0;
    for (const auto& [e, dirLightComp] : reg.dirLights) {
        glm::vec3 dir = dirLightComp.direction;
        std::string base = "dirLights[" + std::to_string(i) + "].";
        shader.setVec3(base + "direction", dir);
        shader.setVec3(base + "color", dirLightComp.color);
        shader.setFloat(base + "intensity", dirLightComp.intensity);
        i++;
    }
}

void RenderSystem::collectRenderItems() {
    opaque.clear();
    transparent.clear();
    reflective.clear();
    instancedOpaque.clear();
    pointLightsGPU.clear();

    // entities
    for (int e : reg.renderableEntities) {
        const MaterialComponent& mat = reg.materials.at(e);
        const glm::mat4& model = reg.worldMatrices.at(e).value;

        if      (mat.isTransparent) transparent.push_back({ e, model });
        else if (mat.isReflective)  reflective.push_back({e, model});
        else                        opaque.push_back({ e, model });

        auto lightIt = reg.pointLights.find(e);
        if (lightIt != reg.pointLights.end()) {
            const PointLightComponent& pl = lightIt->second;
            GpuPointLight gpuLight;
            gpuLight.position = glm::vec3(model[3]); // world position
            gpuLight.color = pl.color;
            gpuLight.intensity = pl.intensity;
            gpuLight.constant = pl.constant;
            gpuLight.linear = pl.linear;
            gpuLight.quadratic = pl.quadratic;
            pointLightsGPU.push_back(gpuLight);
        }
    }

    for (int e : reg.renderableWorlds) {
        World& world = *reg.getWorld(e);
        world.collectInstancedRenderItems(instancedOpaque, glm::mat4(1.0f));
        world.collectRenderItems(transparent, glm::mat4(1.0f));
    }
}

void RenderSystem::collectPointLights() {
    pointLightsGPU.clear();

    for (const RenderItem& item : opaque) {
        auto it = reg.pointLights.find(item.e);
        if (it == reg.pointLights.end()) continue;
        addLight(item.e, glm::vec3(item.model[3]));
    }

        for (const RenderItem& item : transparent) {
        auto it = reg.pointLights.find(item.e);
        if (it == reg.pointLights.end()) continue;
        addLight(item.e, glm::vec3(item.model[3]));
    }

    for (const InstancedRenderItem& batch : instancedOpaque) {
        for (const glm::vec3& pos : batch.positions) {
            auto it = reg.pointLights.find(batch.e);
            if (it == reg.pointLights.end()) continue;
            addLight(batch.e, pos);
        }
    }
}

void RenderSystem::applyDebugState() {
    if (debugSettings.cullFace) glEnable(GL_CULL_FACE);
    else                        glDisable(GL_CULL_FACE);

    glPolygonMode(GL_FRONT_AND_BACK, debugSettings.wireframe ? GL_LINE : GL_FILL);
}

// collectPointLights helper function
void RenderSystem::addLight(int e, const glm::vec3& worldPos) {

    auto it = reg.pointLights.find(e);
    if (it == reg.pointLights.end()) {
        std::cout << "[addLight] entity point light component is null" << std::endl;
        return;
    }

    const PointLightComponent& pl = reg.pointLights.at(e);
    GpuPointLight gpuLight;
    gpuLight.position = worldPos;
    gpuLight.color = pl.color;
    gpuLight.intensity = pl.intensity;
    gpuLight.constant = pl.constant;
    gpuLight.linear = pl.linear;
    gpuLight.quadratic = pl.quadratic;
    pointLightsGPU.push_back(gpuLight);
}

void RenderSystem::renderFrame()
{
    const Camera& cam = player.getCamera();
    const glm::mat4 view = cam.GetViewMatrix();

    for (auto& [e, fb] : reg.framebuffers) {
        const glm::mat4& model = reg.worldMatrices.at(e).value;

        const glm::vec4 rect = cam.getScreenRect(model, engineSettings.getProjectionMatrix());
        if (rect.z <= 0.0f || rect.w <= 0.0f) continue;

        glm::vec3 P = glm::vec3(model[3]);
        glm::vec3 N = glm::normalize(glm::vec3(model[2]));        // local +Z = quad normal
        if (glm::dot(cam.Position - P, N) <= 0.0f) continue;      // viewing the back side

        glm::mat4 R = reflectionMatrix(P, N);
        glm::vec3 reflectedPos = glm::vec3(R * glm::vec4(cam.Position, 1.0f));

        clipPlane = glm::vec4(N, -glm::dot(N, P) - 0.01f);        // keep only the front side

        renderView(view * R, reflectedPos, fb.fbo, rect, true);
    }

    renderView(view, cam.Position);
    drawOutline();
}

void RenderSystem::renderView(const glm::mat4& view, const glm::vec3& viewPos, unsigned int fbo, const glm::vec4& scissor, bool mirrored)
{
    const bool useScissor = scissor.z > 0.0f && scissor.w > 0.0f;

    if (fbo) {
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glViewport(0, 0, engineSettings.screenWidth, engineSettings.screenHeight);

        if (useScissor) {
            glEnable(GL_SCISSOR_TEST);
            glScissor((int)scissor.x, (int)scissor.y, (int)scissor.z, (int)scissor.w);
        }

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    } else {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, engineSettings.screenWidth, engineSettings.screenHeight);
    }

    clipEnabled = mirrored;
    if (mirrored) { glFrontFace(GL_CW); glEnable(GL_CLIP_DISTANCE0); }

    applyDebugState();
    collectRenderItems();
    collectPointLights();

    // --- opaque pass ---
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    if (opaque.empty())
        std::cout << "[RenderSystem] WARNING: opaque list is empty, nothing will be drawn this pass\n";

    for (const auto& item : opaque)
        render(item, view, viewPos);

    for (int worldEntity : reg.renderableWorlds) {
        int worldShaderId = reg.worlds.at(worldEntity).shaderId;
        renderInstanced(instancedOpaque, worldShaderId, view, viewPos);
    }

    // --- reflective pass (main view only) ---
    if (!fbo) {
        for (const auto& item : reflective)
            render(item, view, viewPos);
    }

    // --- transparent pass ---
    std::sort(transparent.begin(), transparent.end(),
        [&](const RenderItem& a, const RenderItem& b) {
            return glm::distance2(viewPos, glm::vec3(a.model[3])) > glm::distance2(viewPos, glm::vec3(b.model[3]));
        });

    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    for (const auto& item : transparent)
        render(item, view, viewPos);

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    if (mirrored) { glFrontFace(GL_CCW); glDisable(GL_CLIP_DISTANCE0); }
    clipEnabled = false;

    if (fbo) {
        glDisable(GL_SCISSOR_TEST);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
}

void RenderSystem::drawOutline() {
    const auto& camera = player.getCamera();

    for (auto& [e, worldComp] : reg.worlds) {

        // Warning: entity does not have shader, must use worldComp ids
        Shader* shader = reg.getShaderWithId(worldComp.shaderId);
        Shader* outlineShader = reg.getOutlineShaderWithId(worldComp.outlineShaderId);
        World& world = *reg.getWorldWithId(worldComp.worldId);

        if (player.getHasSelectedBlock() && outlineShader) {

            glm::vec3 selectedPos = player.getSelectedBlockPos();
            int selectedBlock = world.getBlock(selectedPos);
            int meshId = reg.getMeshId(selectedBlock);

            glm::mat4 targetModel = glm::translate(glm::mat4(1.0f), blockCenter(selectedPos));
            glm::mat4 outlineModel = glm::scale(targetModel, glm::vec3(1.05f));

            glDepthFunc(GL_LEQUAL);
            glStencilFunc(GL_ALWAYS, 1, 0xFF);
            glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
            glStencilMask(0xFF);

            // silhouette pass: stencil/depth only, never touch color
            glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);

            shader->use();
            shader->setMat4("view", camera.GetViewMatrix());
            shader->setMat4("projection", engineSettings.getProjectionMatrix());
            shader->setMat4("model", targetModel);
            drawMesh(meshId);

            glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

            glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
            glStencilMask(0x00);
            glDepthMask(GL_FALSE);

            outlineShader->use();
            outlineShader->setMat4("view", camera.GetViewMatrix());
            outlineShader->setMat4("projection", engineSettings.getProjectionMatrix());
            outlineShader->setMat4("model", outlineModel);
            outlineShader->setVec3("outlineColor", world.getOutlineColor());

            drawMesh(meshId);

            glDepthFunc(GL_LESS);
            glDepthMask(GL_TRUE);
            glStencilMask(0xFF);
            glStencilFunc(GL_ALWAYS, 1, 0xFF);
            glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
        }
    }
}

glm::mat4 RenderSystem::reflectionMatrix(const glm::vec3& P, const glm::vec3& N) {
    float d = -glm::dot(N, P);               // plane: N·X + d = 0
    glm::mat4 R(1.0f);
    for (int c = 0; c < 3; c++)
        for (int r = 0; r < 3; r++)
            R[c][r] = (r == c ? 1.0f : 0.0f) - 2.0f * N[r] * N[c];
    R[3] = glm::vec4(-2.0f * d * N, 1.0f);
    return R;
}