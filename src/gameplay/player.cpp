#include "player.h"

#include "core/utils.h"
#include "diagnostics/log.h"

bool Player::lookingAtBlock(glm::vec3& hit)
{
    if (!world) {
        Log::error("Player", "lookingAtBlock failed: World pointer is null");
        return false;
    }

    bool hasHit = traverseDDA(camera.Position, camera.Front,
        [this](int x, int y, int z) {
            return world->isBlockSolid(glm::vec3(x, y, z));
        }, hit);

    if (hasHit) {
        int block = world->getBlock(hit);
        if (block) {
            selectedBlock = block;
            selectedBlockPos = hit;
            hasSelectedBlock = true;
        }
        else {
            Log::error("Player", "lookingAtBlock: Hit location returned invalid block (0)");
            hasSelectedBlock = false;
        }
    }
    else {
        hasSelectedBlock = false;
    }

    return hasHit;
}

bool Player::placeBlock()
{
    if (!world) {
        Log::error("Player", "placeBlock failed: World pointer is null");
        return false;
    }

    if (blockToPlace == 0) {
        Log::warn("Player", "placeBlock failed: no block selected in palette");
        return false;
    }

    glm::vec3 hitBlock(0.0f);
    if (!lookingAtBlock(hitBlock)) return false;

    RaycastHit3D rayHit = intersectRayAABB3D(camera.Position, camera.Front, hitBlock);
    if (!rayHit.collided) return false;

    glm::vec3 faceOffset = getFaceOffset(rayHit.face);
    if (faceOffset == glm::vec3(0.0f)) return false;

    glm::vec3 targetPos = hitBlock + faceOffset;

    if (world->isWithinBounds(targetPos) && !world->isBlockSolid(targetPos)) {
        world->setBlock(blockToPlace, targetPos);
        return true;
    }

    return false;
}

bool Player::breakBlock()
{
    if (!world) {
        Log::error("Player", "breakBlock failed: World pointer is null");
        return false;
    }

    glm::vec3 hitBlock(0.0f);
    if (!lookingAtBlock(hitBlock)) return false;

    if (!world->isBlockSolid(hitBlock)) return false;

    world->removeBlock(hitBlock);
    return true;
}