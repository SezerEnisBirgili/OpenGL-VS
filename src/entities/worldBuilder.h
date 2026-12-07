#pragma once

#include <string>
#include "entities/registry.h"
#include "world/world.h"

struct WorldBuilder {
    Registry& reg;
    int e;
    World* worldPtr;

    static WorldBuilder create(Registry& reg, const std::string& name, int chunkX = 16, int chunkY = 16, int chunkZ = 16, int worldShader = 0, int outlineShader = 0) {
        int storedWorldId = reg.registerWorld(chunkX, chunkY, chunkZ);
        int worldEntityId = reg.create(name);

        addWorld(reg, worldEntityId, storedWorldId, worldShader, outlineShader);

        World* ptr = reg.getWorld(worldEntityId);
        return WorldBuilder{ reg, worldEntityId, ptr };
    }

    WorldBuilder& platform(int blockEntityId, int width, int length) {
        if (worldPtr) { worldPtr->createPlatform(blockEntityId, width, length); }
        return *this;
    }

    WorldBuilder& outlineColor(const glm::vec3& color) {
        if (worldPtr) { worldPtr->setOutlineColor(color); }
        return *this;
    }

    WorldBuilder& wall(int blockEntityId, const glm::vec3& origin, int width, int height) {
        if (worldPtr) { worldPtr->createWall(blockEntityId, origin, width, height); }
        return *this;
    }

    operator int() const { return e; }
};