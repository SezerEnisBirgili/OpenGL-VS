#pragma once


#include "renderer/gl/mesh.h"

class MeshDrawer 
{
public:
    void draw(const Mesh& mesh) const;
    void drawInstanced(const Mesh& mesh, int count) const;
    void uploadInstancePositions(const Mesh& mesh, const std::vector<glm::vec3>& positions) const;
};