#include "mirrorPass.h"
#include "core/settings.h"
#include "ecs/registry.h"

void MirrorPass::execute(const FrameContext& ctx) const
{
    for (const auto& [e, fb] : registry.mirrorFramebuffers) {
        ViewParams params;
        if (!buildMirrorView(e, fb.fbo, ctx, params))
            continue;                                  // off screen or seen from behind

        viewRenderer.renderView(params, ctx);
    }
}

glm::mat4 MirrorPass::reflectionMatrix(const glm::vec3& planePoint, const glm::vec3& planeNormal) const
{
    // check docs/footnotes/mirror.md for details
    
    glm::vec3 normal = glm::normalize(planeNormal);
    float planeOffset = -glm::dot(normal, planePoint);

    glm::mat3 reflectionBasis = glm::mat3(1.0f) - 2.0f * glm::outerProduct(normal, normal);
    glm::vec3 reflectionTranslation = -2.0f * planeOffset * normal;

    glm::mat4 reflectionMatrix(reflectionBasis);
    reflectionMatrix[3] = glm::vec4(reflectionTranslation, 1.0f);

    return reflectionMatrix;
}

bool MirrorPass::buildMirrorView(int mirrorEntity, unsigned int mirrorFbo, const FrameContext& ctx, ViewParams& out) const
{
    const Camera& cam = player.getCamera();
    const glm::mat4  camView = cam.GetViewMatrix();
    const glm::mat4& model   = registry.worldMatrices.at(mirrorEntity).value;

    
    const glm::vec4 rect = getScreenRect(camView, model, engineSettings.getProjectionMatrix());

    // on screen?
    if (rect.z <= 0.0f || rect.w <= 0.0f) return false;

    
    const glm::vec3 P = glm::vec3(model[3]);
    const glm::vec3 N = glm::normalize(glm::vec3(model[2]));   // local +Z = quad normal

    // front side facing the camera?
    if (glm::dot(cam.Position - P, N) <= 0.0f) return false;

    // the reflected view
    const glm::mat4 R = reflectionMatrix(P, N);

    out.view           = camView * R;
    out.viewPos        = glm::vec3(R * glm::vec4(cam.Position, 1.0f));
    out.fbo            = mirrorFbo;
    out.scissor        = rect;
    out.mirrored       = true;
    out.drawReflective = false;
    out.useClipPlane   = true;
    out.clipPlane      = glm::vec4(N, -glm::dot(N, P) - 0.01f);   // keep only the front side
    return true;
}

glm::vec4 MirrorPass::getScreenRect(const glm::mat4& view, const glm::mat4& model, const glm::mat4& proj, int pad) const
{
    // this is for mirror which is assumed to be a simple plane
    int count = 4;
    const glm::vec3 localPoints[4] = { {-0.5f,-0.5f,0}, {0.5f,-0.5f,0}, {0.5f,0.5f,0}, {-0.5f,0.5f,0} };

    const int W = engineSettings.screenWidth;
    const int H = engineSettings.screenHeight;

    glm::vec2 mn( 1e9f), mx(-1e9f);
    int behind = 0;

    for (int i = 0; i < count; i++) {
        glm::vec3 world = glm::vec3(model * glm::vec4(localPoints[i], 1.0f));
        glm::vec2 s = worldToScreen(view, world, proj);

        // corner behind camera
        if (s == glm::vec2(-1.0f)) { behind++; continue; }
        mn = glm::min(mn, s);
        mx = glm::max(mx, s);
    }

    // entirely behind the camera
    if (behind == count) return glm::vec4(0.0f);   

    // straddles the camera plane
    if (behind > 0) {                              
        mn = glm::vec2(0.0f);
        mx = glm::vec2(W, H);
    }

    int x0 = std::max(0, (int)std::floor(mn.x) - pad);
    int y0 = std::max(0, (int)std::floor(mn.y) - pad);
    int x1 = std::min(W, (int)std::ceil (mx.x) + pad);
    int y1 = std::min(H, (int)std::ceil (mx.y) + pad);

    // off-screen
    if (x1 <= x0 || y1 <= y0) return glm::vec4(0.0f);

    return glm::vec4(x0, y0, x1 - x0, y1 - y0);
}

glm::vec2 MirrorPass::worldToScreen(const glm::mat4& view, const glm::vec3& worldPos, const glm::mat4& proj) const
{
    glm::vec4 clip = proj * view * glm::vec4(worldPos, 1.0f);

    if (clip.w <= 0.0f) return glm::vec2(-1.0f); // behind camera
    
    glm::vec2 ndc = glm::vec2(clip) / clip.w;
    return (ndc * 0.5f + 0.5f) * glm::vec2(engineSettings.screenWidth, engineSettings.screenHeight);
}