#include "renderCollector.h"

#include "diagnostics/log.h"
#include "ecs/components.h"
#include "ecs/registry.h"


void RenderCollector::collectRenderItems(FrameContext& ctx) const
{
    std::vector<RenderItem>& opaque = ctx.opaque;
    std::vector<RenderItem>& transparent = ctx.transparent;
    std::vector<RenderItem>& masked = ctx.masked;
    std::vector<RenderItem>& mirrors = ctx.mirrors;
    std::vector<RenderItem>& reflective = ctx.reflective;
    std::vector<InstancedRenderItem>& instancedOpaque = ctx.instancedOpaque;
    std::vector<GpuPointLight>& pointLightsGPU = ctx.pointLightsGPU;

    opaque.clear();
    transparent.clear();
    masked.clear();
    mirrors.clear();
    instancedOpaque.clear();
    pointLightsGPU.clear();
    reflective.clear();

    // entities
    for (int e : registry.renderableEntities) {
        const MaterialComponent& mat = registry.materials.at(e);
        const glm::mat4& model = registry.worldMatrices.at(e).value;

        switch (mat.mode) 
        {
            case RenderMode::Transparent: transparent.push_back({ e, model }); break;
            case RenderMode::Mirror:      mirrors.push_back({ e, model });     break;
            case RenderMode::Reflective:  reflective.push_back({ e, model });  break;
            case RenderMode::Masked:      masked.push_back({ e, model });      break;
            case RenderMode::Opaque:      opaque.push_back({ e, model });      break;
        }

        auto lightIt = registry.pointLights.find(e);
        if (lightIt != registry.pointLights.end()) {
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

    for (int e : registry.renderableWorlds) {

        World& world = *registry.getWorld(e);
        const int first = instancedOpaque.size();
        world.collectInstancedRenderItems(instancedOpaque, glm::mat4(1.0f));

        for (int i = first; i < instancedOpaque.size(); ++i)
            instancedOpaque[i].shaderId = registry.worlds.at(e).shaderId;

        world.collectRenderItems(transparent, glm::mat4(1.0f));
    }
}

void RenderCollector::collectPointLights(FrameContext& ctx) const
{
    std::vector<RenderItem>& opaque = ctx.opaque;
    std::vector<RenderItem>& transparent = ctx.transparent;
    std::vector<InstancedRenderItem>& instancedOpaque = ctx.instancedOpaque;
    std::vector<GpuPointLight>& pointLightsGPU = ctx.pointLightsGPU;

    pointLightsGPU.clear();

    for (const RenderItem& item : opaque) {
        auto it = registry.pointLights.find(item.e);
        if (it == registry.pointLights.end()) continue;
        addLight(ctx, item.e, glm::vec3(item.model[3]));
    }

    for (const RenderItem& item : transparent) {
        auto it = registry.pointLights.find(item.e);
        if (it == registry.pointLights.end()) continue;
        addLight(ctx, item.e, glm::vec3(item.model[3]));
    }

    for (const InstancedRenderItem& batch : instancedOpaque) {
        for (const glm::vec3& pos : batch.positions) {
            auto it = registry.pointLights.find(batch.e);
            if (it == registry.pointLights.end()) continue;
            addLight(ctx, batch.e, pos);
        }
    }
}

void RenderCollector::addLight(FrameContext& ctx, int e, const glm::vec3& worldPos) const
{
    std::vector<GpuPointLight>& pointLightsGPU = ctx.pointLightsGPU;

    auto it = registry.pointLights.find(e);
    if (it == registry.pointLights.end()) {
        Log::warn("RenderCollector", "addLight: entity {} point light component is missing", e);
        return;
    }

    const PointLightComponent& pl = registry.pointLights.at(e);
    GpuPointLight gpuLight;
    gpuLight.position = worldPos;
    gpuLight.color = pl.color;
    gpuLight.intensity = pl.intensity;
    gpuLight.constant = pl.constant;
    gpuLight.linear = pl.linear;
    gpuLight.quadratic = pl.quadratic;
    pointLightsGPU.push_back(gpuLight);
}

void RenderCollector::collect(FrameContext& ctx) const
{
    collectRenderItems(ctx);
    collectPointLights(ctx);
}