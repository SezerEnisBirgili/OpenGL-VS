#include "materialBinder.h"

#include "ecs/registry.h"
#include "core/settings.h"
#include "renderer/gl/shader.h"

void MaterialBinder::uploadPointLights(const Shader& shader, const FrameContext& ctx, bool enabled) const 
{
    // must match lit.frag
    constexpr size_t MAX_POINT_LIGHTS = 16; 

    const auto& pointLightsGPU = ctx.pointLightsGPU;
    const size_t count = std::min(pointLightsGPU.size(), MAX_POINT_LIGHTS);

    Log::warnOnce("light-limit", pointLightsGPU.size() > MAX_POINT_LIGHTS, "Lighting", "{} point lights exceeds limit of only {} point lights", pointLightsGPU.size(), MAX_POINT_LIGHTS);

    shader.setBool("pointLightsEnabled", lightSettings.pointLightsEnabled);
    shader.setInt("numPointLights", (int)ctx.pointLightsGPU.size());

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

void MaterialBinder::uploadDirLights(const Shader& shader, bool enabled) const {

    // if not enabled, skip directional lights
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

void MaterialBinder::bindView(const Shader& shader, const ViewParams& params, const FrameContext& ctx) const
{
    const glm::mat4 view = params.view;
    const glm::vec3 viewPos = params.viewPos;
    const bool useClipPlane = params.useClipPlane;
    const glm::vec4 clipPlane = params.clipPlane;

    shader.use();

    shader.setFloat("ambientStrength", lightSettings.ambientStrength);
    shader.setVec3("ambientColor", lightSettings.ambientColor);
    shader.setMat4("view", view);
    shader.setMat4("projection", engineSettings.getProjectionMatrix());
    shader.setVec3("viewPos", viewPos);

    shader.setBool("debugFaces", debugSettings.showFaceColors);
    shader.setBool("useClipPlane", useClipPlane);
    shader.setVec4("clipPlane", clipPlane);

    uploadPointLights(shader, ctx);
    uploadDirLights(shader, lightSettings.dirLightEnabled);
}

void MaterialBinder::bindObject(const Shader& shader, const MaterialComponent& mat, const glm::mat4& model) const
{
    shader.setMat4("model", model);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mat.diffuseTexture);
    shader.setInt("material.diffuse", 0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, mat.specularTexture);
    shader.setInt("material.specular", 1);

    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_CUBE_MAP, environmentSettings.skyboxCubemap);
    shader.setInt("skybox", 2);
    glActiveTexture(GL_TEXTURE0);

    shader.setVec3("material.color", mat.color);
    shader.setFloat("material.shininess", mat.shininess);
    shader.setFloat("material.emissive", mat.emissive);
    shader.setFloat("material.alphaCutoff", mat.alphaCutoff);
    shader.setFloat("material.alpha", mat.alpha);
    shader.setInt("material.mode", static_cast<int>(mat.mode));

    // global light settings override
    shader.setInt("material.lightingMode", static_cast<int>(lightSettings.lightingMode));
}