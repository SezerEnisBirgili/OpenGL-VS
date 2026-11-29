#pragma once

#include <vector>

#include "renderer/transform.h"
#include "renderer/material.h"
#include "renderer/mesh.h"

struct ModelNode
{
    Mesh* mesh = nullptr;
    Material* material = nullptr;
    Transform transform;
    int parent = -1;
};
struct Model
{
    std::string directory;
    std::vector<ModelNode> nodes;
};

