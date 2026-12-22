#include "skyBox.h"

#include "core/paths.h"
#include "core/settings.h"
#include "core/utils.h"

#include "ecs/registry.h"

#include "io/textureLoader.h"

#include "renderer/frame/materialBinder.h"
#include "renderer/frame/meshDrawer.h"
#include "renderer/gl/vertexData.h"



SkyBox::SkyBox(Registry& reg, MeshDrawer& drawer, MaterialBinder& binder) : registry(reg), drawer(drawer), binder(binder)
{
    std::vector<Vertex> cubeVerts = floatArrayToVertexVector(basicCubeVertices, static_cast<int>(std::size(basicCubeVertices)));
    std::vector<unsigned int> cubeIdx(std::begin(::cubeIndices), std::end(::cubeIndices));

    skyBoxMeshId = reg.registerMesh(cubeVerts, cubeIdx, "skyBoxMesh");
    skyBoxShaderId = reg.registerShader(paths::SHADER_DIR + "skybox.vert", paths::SHADER_DIR + "skybox.frag");

    std::vector<std::string> faces {
        paths::TEXTURE_DIR + "/skybox/right.png",
        paths::TEXTURE_DIR + "/skybox/left.png",
        paths::TEXTURE_DIR + "/skybox/top.png",
        paths::TEXTURE_DIR + "/skybox/bottom.png",
        paths::TEXTURE_DIR + "/skybox/front.png",
        paths::TEXTURE_DIR + "/skybox/back.png"
    };

    skyBoxTextureId = loadCubeMapTextures(registry, faces, 1, true);
    environmentSettings.skyboxCubemap = skyBoxTextureId;
}

void SkyBox::applySkyBox(const ViewParams& params) const
{   
    const Shader& shader = registry.getShaderWithId(skyBoxShaderId);
    const Mesh& mesh = registry.getMeshWithId(skyBoxMeshId);

    // skybox should not be affected by translation
    const glm::mat4 view = glm::mat4(glm::mat3(params.view));

    glBindFramebuffer(GL_FRAMEBUFFER, params.fbo);

    // 1.0 depth passes
    glDepthFunc(GL_LEQUAL);
    // read-only depth buffer
    glDepthMask(GL_FALSE);
    // Render inner faces of the cube since the camera sits inside it
    glDisable(GL_CULL_FACE);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, skyBoxTextureId);

    shader.use();
    shader.setInt("skybox", 0);
    shader.setMat4("view", view);
    shader.setMat4("projection", engineSettings.getProjectionMatrix());

    drawer.draw(mesh);


    glEnable(GL_CULL_FACE);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);

}
