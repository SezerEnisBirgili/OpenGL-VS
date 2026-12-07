#pragma once

#include "renderer/mesh.h"
#include "renderer/shader.h"    
#include "renderer/IRenderable.h"
#include "ecs/registry.h"
#include "gameplay/player.h"

#include <vector>

class RenderSystem {
private:
    Player& player;
    Registry& reg;

    std::vector<RenderItem> opaque;
    std::vector<RenderItem> transparent;
    std::vector<RenderItem> reflective;
    std::vector<InstancedRenderItem> instancedOpaque;
    std::vector<GpuPointLight> pointLightsGPU;

    bool      clipEnabled = false;
    glm::vec4 clipPlane   = glm::vec4(0.0f);

    void uploadInstancePositions(Mesh* mesh, const std::vector<glm::vec3>& positions);
    void drawMesh(int m);
    void drawMeshInstanced(Mesh* mesh, int count);
    void render(const RenderItem renderable, const glm::mat4& view, const glm::vec3& viewPos);
    void renderView(const glm::mat4& view, const glm::vec3& viewPos, unsigned int fbo = 0, const glm::vec4& scissor = glm::vec4(0.0f), bool mirrored = false);
    void renderInstanced(const std::vector<InstancedRenderItem>& items, int shader, const glm::mat4& view, const glm::vec3& viewPos);
    void uploadLights(Shader& shader);
    void uploadDirLights(const Registry& reg, Shader& shader, bool enabled);
    void collectRenderItems();
    void collectPointLights();
    void drawOutline();

    void applyDebugState();

    // helpers
    void addLight(int e, const glm::vec3& worldPos);
    glm::mat4 reflectionMatrix(const glm::vec3& P, const glm::vec3& N);

public:
    RenderSystem(Registry& r, Player& p) : reg(r), player(p) {}
    void renderFrame();
};