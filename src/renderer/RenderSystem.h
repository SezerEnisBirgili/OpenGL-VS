#pragma once

#include "renderer/frameBuffer.h"
#include "renderer/mesh.h"
#include "renderer/shader.h"    
#include "renderer/IRenderable.h"
#include "renderer/postProcessor.h"

#include "ecs/registry.h"

#include "gameplay/player.h"

#include <vector>

class RenderSystem {
private:
    Player& player;
    Registry& reg;
    PostProcessor postProcessor;
    FrameBufferData mainFrameBuffer;
    FrameBufferData preFrameBuffer;
    FrameBufferData postFrameBuffer;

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
    void renderView(const glm::mat4& view, const glm::vec3& viewPos, unsigned int fbo, const glm::vec4& scissor = glm::vec4(0.0f), bool mirrored = false);
    void renderInstanced(const std::vector<InstancedRenderItem>& items, int shader, const glm::mat4& view, const glm::vec3& viewPos);
    void uploadLights(Shader& shader);
    void uploadDirLights(const Registry& reg, Shader& shader, bool enabled);
    void collectRenderItems();
    void collectPointLights();
    void renderMirrors(const Camera& cam);
    void setMirrorState(bool enabled);
    void beginView(unsigned int fbo, const glm::vec4& scissor, bool mirrored);
    void endView(bool mirrored);
    void drawItems(const std::vector<RenderItem>& items, const glm::mat4& view, const glm::vec3& viewPos);
    void drawOpaquePass(const glm::mat4& view, const glm::vec3& viewPos);
    void drawReflectivePass(const glm::mat4& view, const glm::vec3& viewPos);
    void drawTransparentPass(const glm::mat4& view, const glm::vec3& viewPos);
    void drawOutline(unsigned int fbo = 0);
    void presentToScreen(const FrameBufferData& fb);

    const FrameBufferData& runPostProcess(std::vector<PostProcessEffect>& activeEffects);

    void applyDebugState();

    // helpers
    void addLight(int e, const glm::vec3& worldPos);
    glm::mat4 reflectionMatrix(const glm::vec3& P, const glm::vec3& N);

public:
    RenderSystem(Registry& r, Player& p) : reg(r), player(p), postProcessor(reg), 
        mainFrameBuffer(createFrameBuffer()),
        preFrameBuffer(createFrameBuffer()),
        postFrameBuffer(createFrameBuffer()) {}
    void renderFrame();
};