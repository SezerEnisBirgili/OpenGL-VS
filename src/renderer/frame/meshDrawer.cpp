#include "meshDrawer.h"

void MeshDrawer::draw(const Mesh& mesh) const 
{
    glBindVertexArray(mesh.VAO);
    // don't let non-instanced draws read leftover aInstancePos
    glDisableVertexAttribArray(3);

    glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void MeshDrawer::drawInstanced(const Mesh& mesh, int count) const 
{
    glBindVertexArray(mesh.VAO);
    glDrawElementsInstanced(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, 0, count);
    glBindVertexArray(0);
}

void MeshDrawer::uploadInstancePositions(const Mesh& mesh, const std::vector<glm::vec3>& positions) const 
{
    glBindVertexArray(mesh.VAO);

    glBindBuffer(GL_ARRAY_BUFFER, mesh.instanceVBO);
    glBufferData(GL_ARRAY_BUFFER, positions.size() * sizeof(glm::vec3), positions.data(), GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
    glVertexAttribDivisor(3, 1);

    glBindVertexArray(0);
}