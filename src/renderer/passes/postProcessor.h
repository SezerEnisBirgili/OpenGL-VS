#pragma once

#include "ecs/components.h"
#include "ecs/registry.h"

class Registry;

enum class PostProcessEffect : int {
    NONE = 0,
    GREYSCALE = 1,
    BLUR = 2,
    INVERSE = 3,
    SHARPEN = 4,
    GAMMA = 5
};

struct Quad 
{
    glm::vec2 position;
    glm::vec2 texCoords;
};

class PostProcessor 
{
public:
    PostProcessor(Registry& reg);
    ~PostProcessor();

    void apply(const FrameBufferData& src, FrameBufferData& dst, PostProcessEffect effect);
private:
    Registry& registry;

    GLuint VAO;
    GLuint VBO;

    std::unordered_map<PostProcessEffect, int> shaderInts;
};