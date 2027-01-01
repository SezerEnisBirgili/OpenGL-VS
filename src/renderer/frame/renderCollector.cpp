#include "renderCollector.h"

#include "ecs/components.h"
#include "ecs/registry.h"

void RenderCollector::collect(FrameContext& ctx) const
{
    collectRenderItems(ctx);
}

void RenderCollector::collectRenderItems(FrameContext& ctx) const
{
    clearContext(ctx);

    collectRenderEntities(ctx);
    collectDirLights(ctx);
    collectRenderWorlds(ctx);
}

void RenderCollector::clearContext(FrameContext& ctx) const
{
    ctx.opaque.clear();
    ctx.transparent.clear();
    ctx.masked.clear();
    ctx.mirrors.clear();
    ctx.reflective.clear();
    ctx.opaqueBlocks.clear();
    ctx.transparentBlocks.clear();
    ctx.pointLightsGPU.clear();
    ctx.dirLightsGPU.clear();
}


void RenderCollector::collectRenderEntities(FrameContext& ctx) const
{
    for (int e : registry.renderableEntities)
    {
        collectRenderEntity(ctx, e);
    }
}

void RenderCollector::collectDirLights(FrameContext& ctx) const
{
    for (const auto& [e, dirlightComp] : registry.dirLights)
    {
        collectDirLight(ctx, dirlightComp);
    }
}

void RenderCollector::collectRenderWorlds(FrameContext& ctx) const
{
    for (int e : registry.renderableWorlds)
    {
        collectRenderWorld(ctx, e);
    }
}

void RenderCollector::collectRenderEntity(FrameContext& ctx, int e) const
{
    const MaterialComponent& mat = registry.materials.at(e);
    const glm::mat4& model = registry.worldMatrices.at(e).value;
    const glm::vec3 worldPos = glm::vec3(model[3]);

    switch (mat.mode)
    {
        case RenderMode::Transparent: ctx.transparent.push_back({ e, model }); break;
        case RenderMode::Mirror:      ctx.mirrors.push_back({ e, model });     break;
        case RenderMode::Reflective:  ctx.reflective.push_back({ e, model });  break;
        case RenderMode::Masked:      ctx.masked.push_back({ e, model });      break;
        case RenderMode::Opaque:      ctx.opaque.push_back({ e, model });      break;
    }

    auto lightIt = registry.pointLights.find(e);
    if (lightIt != registry.pointLights.end())
    {
        collectPointLight(ctx, lightIt->second, worldPos);
    }
}

void RenderCollector::collectRenderWorld(FrameContext& ctx, int e) const
{
    const World& world = registry.getWorld(e);
    const int shaderId = registry.getWorldShaderId(e);

    world.collectInstancedRenderItems(ctx.opaqueBlocks, glm::mat4(1.0f));
    world.collectRenderItems(ctx.transparentBlocks, glm::mat4(1.0f));

    // opaque blocks
    for (InstancedRenderItem& batch : ctx.opaqueBlocks)
    {
        batch.shaderId = shaderId;

        auto lightIt = registry.pointLights.find(batch.e);
        if (lightIt == registry.pointLights.end()) continue;

        for (const glm::vec3& pos : batch.positions)
            collectPointLight(ctx, lightIt->second, pos);
    }

    // transparent blocks
    for (const RenderItem& item : ctx.transparentBlocks)
    {
        auto lightIt = registry.pointLights.find(item.e);
        if (lightIt != registry.pointLights.end())
            collectPointLight(ctx, lightIt->second, glm::vec3(item.model[3]));
    }
}

void RenderCollector::collectDirLight(FrameContext& ctx, const DirLightComponent& dirlightComp) const
{
    GpuDirLight gpuLight;
    gpuLight.direction = dirlightComp.direction;
    gpuLight.color = dirlightComp.color;
    gpuLight.intensity = dirlightComp.intensity;
    ctx.dirLightsGPU.push_back(gpuLight);
}

void RenderCollector::collectPointLight(FrameContext& ctx, const PointLightComponent& pl, const glm::vec3& worldPos) const
{
    GpuPointLight gpuLight;
    gpuLight.position = worldPos;
    gpuLight.color = pl.color;
    gpuLight.intensity = pl.intensity;
    gpuLight.constant = pl.constant;
    gpuLight.linear = pl.linear;
    gpuLight.quadratic = pl.quadratic;
    ctx.pointLightsGPU.push_back(gpuLight);
}
