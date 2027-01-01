#pragma once

#include <glm/glm.hpp>

#include "camera.h"
#include "world/world.h"

class Player {
public:
    Player() = default;

    void setWorld(World& w) { world = &w; }
    void setCamera(const Camera& cam) { camera = cam; }
    const Camera& getCamera() const { return camera; } 
    void updateCamera(float dt) { camera.UpdateRotation(dt); camera.UpdatePosition(dt); }
    void moveCamera(Camera_Movement direction, float dt) { camera.ProcessKeyboard(direction, dt); }
    void rotateCamera(float xoffset, float yoffset)      { camera.ProcessMouseMovement(xoffset, yoffset); }
    void zoomCamera(float yoffset)                       { camera.ProcessMouseScroll(yoffset); }
    void setCameraPosition(const glm::vec3& position) { camera.Position = position; }
    bool getHasSelectedBlock() const { return hasSelectedBlock; }
    int  getSelectedBlock() const { return selectedBlock; }
    glm::vec3 getSelectedBlockPos() const { return selectedBlockPos; }

    void changeSelectedBlock(int e) { blockToPlace = e; }
    int  getBlockToPlace() const { return blockToPlace; }

    bool lookingAtBlock(glm::vec3& hit);
    bool placeBlock();
    bool breakBlock();

private:
    World* world = nullptr;
    Camera camera{};
    bool hasSelectedBlock = false;
    int selectedBlock = 0;
    int blockToPlace = 0;
    glm::vec3 selectedBlockPos = glm::vec3(0.0f);
};