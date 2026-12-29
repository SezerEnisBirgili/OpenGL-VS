#include "postProcessor.h"

#include "core/paths.h"
#include "core/settings.h"
#include "renderer/gl/shader.h"


PostProcessor::PostProcessor(Registry& reg) : registry(reg)
{
     Quad quad[] = {
        // position        texCoords
        { { -1.0f,  1.0f },{ 0.0f, 1.0f } },   // top left
        { { -1.0f, -1.0f },{ 0.0f, 0.0f } },   // bottom left
        { {  1.0f, -1.0f },{ 1.0f, 0.0f } },   // bottom right

        { { -1.0f,  1.0f },{ 0.0f, 1.0f } },   // top left
        { {  1.0f, -1.0f },{ 1.0f, 0.0f } },   // bottom right
        { {  1.0f,  1.0f },{ 1.0f, 1.0f } }    // top right
    };

    glGenBuffers(1, &VBO);
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Quad), (void*)offsetof(Quad, position));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Quad), (void*)offsetof(Quad, texCoords));

    glBindVertexArray(0);

    int basicShader = registry.registerShader(paths::SHADER_DIR + "basic.vert", paths::SHADER_DIR + "basic.frag");
    int greyscaleShader = registry.registerShader(paths::SHADER_DIR + "greyscale.vert", paths::SHADER_DIR + "greyscale.frag");
    int sharpenShader = registry.registerShader(paths::SHADER_DIR + "sharpen.vert", paths::SHADER_DIR + "sharpen.frag");
    int inverseShader = registry.registerShader(paths::SHADER_DIR + "inverse.vert", paths::SHADER_DIR + "inverse.frag");
    int gammaShader = registry.registerShader(paths::SHADER_DIR + "gamma.vert", paths::SHADER_DIR + "gamma.frag");

    shaderInts[PostProcessEffect::NONE] = basicShader;
    shaderInts[PostProcessEffect::GREYSCALE] = greyscaleShader;
    shaderInts[PostProcessEffect::SHARPEN] = sharpenShader;
    shaderInts[PostProcessEffect::INVERSE] = inverseShader;
    shaderInts[PostProcessEffect::GAMMA] = gammaShader;

}

PostProcessor::~PostProcessor()
{
    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &VAO);
}

void PostProcessor::apply(const FrameBufferData& src, FrameBufferData& dst, PostProcessEffect effect)
{
    const Shader& shader = registry.getShaderWithId(shaderInts.at(effect));
    shader.use();

    glBindFramebuffer(GL_FRAMEBUFFER, dst.fbo);
    glViewport(0, 0, engineSettings.screenWidth, engineSettings.screenHeight);
    glDisable(GL_DEPTH_TEST);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, src.texture);
    shader.setInt("screenTexture", 0);

    if (effect == PostProcessEffect::GAMMA)
        shader.setFloat("gammaOffset", engineSettings.gammaOffset);

    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);

    glEnable(GL_DEPTH_TEST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}