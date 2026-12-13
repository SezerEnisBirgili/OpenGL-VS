#pragma once

#include "ecs/components.h"
#include "ecs/registry.h"

class Registry;

enum class PostProcessEffect 
{
	GREYSCALE,
	BLUR,
	INVERSE,
    SHARPEN,
	NONE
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