#include "shadowPass.h"

#include "core/paths.h"
#include "core/settings.h"
#include "renderer/frame/RenderData.h"
#include "ecs/registry.h"

ShadowPass::ShadowPass(Registry& registry, const MeshDrawer& drawer, const ViewRenderer& viewRenderer)
    : registry{ registry }, viewRenderer{ viewRenderer }, drawer{ drawer }
    , depthShaderId{ registry.registerShader(paths::SHADER_DIR + "shadowDepth.vert", paths::SHADER_DIR + "shadowDepth.frag") }
    , SHADOW_WIDTH{ GlobalLightSettings::SHADOW_WIDTH }
    , SHADOW_HEIGHT{ GlobalLightSettings::SHADOW_HEIGHT }
{
    for (std::size_t i = 0; i < GlobalLightSettings::MAX_DIR_LIGHTS; ++i) {
        shadowMaps[i] = createShadowMap();
    }
}

void ShadowPass::execute(const FrameContext& ctx) const
{
    shadowDepthDraw(ctx);
}

ShadowMap ShadowPass::createShadowMap() const
{
        ShadowMap target{};

        glGenFramebuffers(1, &target.fbo);
        glGenTextures(1, &target.depthTexture);
        glBindTexture(GL_TEXTURE_2D, target.depthTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
        //float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        //glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

        return target;
}

void ShadowPass::bindShadowMap(const ShadowMap& target) const 
{
    glBindFramebuffer(GL_FRAMEBUFFER, target.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, target.depthTexture, 0);

    // we only want depth, no need to draw colors
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
}

glm::mat4 ShadowPass::createLightView(const glm::vec3& direction) const 
{
    glm::vec3 lightDir = glm::normalize(direction);
    glm::vec3 center(0.0f);
    
    // how far back to place the virtual light camera
    float distance = 10.0f; 
    glm::vec3 lightPos = center - lightDir * distance;

    // lookAt breaks if the direction is parallel to the up vector
    glm::vec3 up = std::abs(lightDir.y) > 0.99f ? glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(0.0f, 1.0f, 0.0f);

    glm::mat4 lightView = glm::lookAt(lightPos, center, up);

    return lightView;
}

void ShadowPass::drawList(const Shader& shader, const std::vector<RenderItem>& items) const
{
    for (const RenderItem& item : items)
    {
        shader.setMat4("model", item.model);
        drawer.draw(registry.getMesh(item.e));
    }
}

void ShadowPass::shadowDepthDraw(const FrameContext& ctx) const
{
    const Shader& shader = registry.getShaderWithId(depthShaderId);
    const glm::mat4 lightProjection = glm::ortho(-10.0f, 10.0f, -10.0f, 10.0f, GlobalLightSettings::SHADOW_NEAR_PLANE, GlobalLightSettings::SHADOW_FAR_PLANE);
    shader.use();

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    
    std::size_t i = 0;
    for (const auto& [entity, light] : registry.dirLights)
    {
        if (i >= GlobalLightSettings::MAX_DIR_LIGHTS) break;

        const ShadowMap& shadowMap = shadowMaps[i];
        shader.setMat4("lightSpaceMatrix", lightProjection * createLightView(light.direction));

        glViewport(0, 0, GlobalLightSettings::SHADOW_WIDTH, GlobalLightSettings::SHADOW_HEIGHT);
        glBindFramebuffer(GL_FRAMEBUFFER, shadowMap.fbo);
        glClear(GL_DEPTH_BUFFER_BIT);

        drawList(shader, ctx.opaque);
        drawList(shader, ctx.masked);
        drawList(shader, ctx.reflective);

        shader.setMat4("model", glm::mat4(1.0f));
        for (const InstancedRenderItem& batch : ctx.opaqueBlocks)
        {
            if (batch.positions.empty()) continue;

            const Mesh& mesh = registry.getMesh(batch.e);
            drawer.uploadInstancePositions(mesh, batch.positions);
            drawer.drawInstanced(mesh, static_cast<int>(batch.positions.size()));
        }

        ++i;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void ShadowPass::shadowDraw(const FrameContext& ctx) const 
{

}