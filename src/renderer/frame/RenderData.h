#pragma once

#include "ecs/components.h"
#include <glm/glm.hpp>

struct RenderItem {
    int       e;
    glm::mat4 model;
};


struct InstancedRenderItem {
    int                    e;
    std::vector<glm::vec3> positions;
    int                    shaderId = 0;
};

struct FrameContext 
{
    std::vector<RenderItem> opaque;
    std::vector<RenderItem> transparent;
    std::vector<RenderItem> masked;
    std::vector<RenderItem> mirrors;
    std::vector<RenderItem> reflective;
    std::vector<InstancedRenderItem> opaqueBlocks;
    std::vector<RenderItem> transparentBlocks;
    std::vector<GpuPointLight> pointLightsGPU;
    std::vector<GpuDirLight> dirLightsGPU;
};

struct ViewParams {
    glm::mat4 view{1.0f};
    glm::vec3 viewPos{0.0f};

    unsigned int fbo = 0;
    glm::vec4 scissor{0.0f};

    bool mirrored       = false;
    bool drawMirrors = true;
    bool useClipPlane   = false;

    glm::vec4 clipPlane{0.0f};
};

class IRenderable {
public:
    virtual ~IRenderable() = default;

    virtual void collectRenderItems(std::vector<RenderItem>& out, const glm::mat4& parentTransform) const = 0;

    virtual void collectInstancedRenderItems(std::vector<InstancedRenderItem>& out, const glm::mat4& parentTransform) const {}
};