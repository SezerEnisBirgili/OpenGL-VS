#pragma once

#include "RenderData.h"
#include <glm/glm.hpp>

class Registry;
class Shader;
struct MaterialComponent;
struct FrameContext;

// sets shader uniforms and binds textures
class MaterialBinder {
public:
    MaterialBinder(const Registry& reg) : reg(reg) {}

    void bindView(const Shader& shader, const ViewParams& params, const FrameContext& ctx) const;

    void bindObject(const Shader& shader, const MaterialComponent& mat, const glm::mat4& model) const;

private:
    void uploadPointLights(const Shader& shader, const FrameContext& ctx, bool enabled = true) const;
    void uploadDirLights(const Shader& shader, bool enabled = true) const;

    const Registry& reg;
};