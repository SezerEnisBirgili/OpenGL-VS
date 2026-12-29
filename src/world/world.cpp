#include "world/world.h"

#include "diagnostics/log.h"
#include "ecs/registry.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <glm/gtc/matrix_transform.hpp>

World::World(Registry* registry, int x, int y, int z) : reg(registry), boundx(x), boundy(y), boundz(z) {
    blocks.resize(x * y * z, 0);
}

int World::getIndex(const glm::vec3& v) const {
    return (int)v.x * boundy * boundz + (int)v.y * boundz + (int)v.z;
}

bool World::isBlockSolid(const glm::vec3& v) const {
    if (!isWithinBounds(v)) return false;

    int e = blocks[getIndex(v)];
    if (e == NULL_ENTITY) return false;

    auto it = reg->materials.find(e);
    if (it == reg->materials.end()) {
        Log::error("World", "isBlockSolid: Entity {} at block position ({}, {}, {}) has no MaterialComponent!",
            e, v.x, v.y, v.z);
        return false;
    }

    return !it->second.isAir;
}

int World::getBlock(const glm::vec3& v) const {
    if (!isWithinBounds(v)) return NULL_ENTITY;
    return blocks[getIndex(v)];
}

void World::setBlock(int e, const glm::vec3& v) {
    if (!isWithinBounds(v)) {
        Log::warn("World", "setBlock: ({}, {}, {}) is out of bounds", v.x, v.y, v.z);
        return;
    }
    blocks[getIndex(v)] = e;
}

void World::removeBlock(const glm::vec3& v) {
    if (isWithinBounds(v)) {
        setBlock(NULL_ENTITY, v);
    }
}

void World::createPlatform(int e, int sizeX, int sizeZ) {
    glm::vec3 v(0.0f);
    for (int x = 0; x < sizeX; x++) {
        for (int z = 0; z < sizeZ; z++) {
            v.x = (float)x;
            v.z = (float)z;
            setBlock(e, v);
        }
    }
}

void World::createWall(int e, const glm::vec3& origin, int width, int height) {
    for (int z = 0; z < width; z++) {
        for (int y = 0; y < height; y++) {
            setBlock(e, origin + glm::vec3(0.0f, (float)y, (float)z));
        }
    }
}

bool World::exportWorldToPath(const std::string& destinationPath) const {

    std::filesystem::path p(destinationPath);
    std::filesystem::path dir = p.parent_path();

    if (!dir.empty() && !std::filesystem::exists(dir)) {
        try {
            std::filesystem::create_directories(dir);
        }
        catch (const std::filesystem::filesystem_error& e) {
            Log::error("World", "Failed to create directory path: {}", e.what());
            return false;
        }
    }

    std::ofstream outFile(destinationPath);
    if (!outFile.is_open()) {
        Log::error("World", "Failed to write to file: {}", destinationPath);
        return false;
    }

    // Build a palette of the blocks actually used (1-based, 0 = empty)
    std::vector<int> palette;
    std::unordered_map<int, int> toIdx;
    for (int e : blocks) {
        if (e != NULL_ENTITY && !toIdx.count(e)) {
            palette.push_back(e);
            toIdx[e] = (int)palette.size();
        }
    }

    outFile << "WORLD2\n";
    outFile << boundx << " " << boundy << " " << boundz << "\n";
    outFile << palette.size() << "\n";

    for (int e : palette) {
        auto nameIt = reg->names.find(e);
        if (nameIt == reg->names.end()) {
            Log::error("World", "Export: block entity {} has no name", e);
            return false;
        }
        outFile << nameIt->second << "\n";
    }

    for (int x = 0; x < boundx; ++x) {
        for (int y = 0; y < boundy; ++y) {
            for (int z = 0; z < boundz; ++z) {
                int e = blocks[getIndex(glm::vec3(x, y, z))];
                outFile << (e == NULL_ENTITY ? 0 : toIdx[e]) << "\n";
            }
        }
    }

    outFile.flush();
    if (!outFile) {
        Log::error("World", "Error occurred while writing to: {}", destinationPath);
        return false;
    }

    outFile.close();
    Log::info("World", "Successfully exported world to: {}", destinationPath);
    return true;
}

bool World::importWorldFromPath(Registry& reg, const std::string& sourcePath) {

    // the file must exist
    if (!std::filesystem::exists(sourcePath)) {
        Log::error("World", "File does not exist at path: {}", sourcePath);
        return false;
    }

    // the file must be readable
    std::ifstream inFile(sourcePath);
    if (!inFile.is_open()) {
        Log::error("World", "Failed to open file for importing: {}", sourcePath);
        return false;
    }

    // it must start with the "WORLD2" header line
    std::string line;
    std::getline(inFile, line);
    if (!line.empty() && line.back() == '\r') line.pop_back();

    if (line != "WORLD2") {
        Log::error("World", "Unsupported world file format (missing WORLD2 header): {}", sourcePath);
        return false;
    }

    // then three integers for the dimensions
    int bx, by, bz;
    if (!(inFile >> bx >> by >> bz)) {
        Log::error("World", "Failed to read dimensions from: {}", sourcePath);
        return false;
    }

    // reject sizes that are non-positive or too large to allocate
    constexpr int MAX_DIM = 1024;
    if (bx <= 0 || by <= 0 || bz <= 0 || bx > MAX_DIM || by > MAX_DIM || bz > MAX_DIM) {
        Log::error("World", "Invalid dimensions {}x{}x{} in: {}", bx, by, bz, sourcePath);
        return false;
    }

    // consume the rest of the dimensions line
    std::getline(inFile, line);

    // palette size
    if (!std::getline(inFile, line)) {
        Log::error("World", "Missing palette size in: {}", sourcePath);
        return false;
    }

    int paletteSize = 0;
    try { paletteSize = std::stoi(line); }
    catch (...) {
        Log::error("World", "Malformed palette size in: {}", sourcePath);
        return false;
    }
    if (paletteSize < 0 || paletteSize > 100000) {
        Log::error("World", "Invalid palette size {} in: {}", paletteSize, sourcePath);
        return false;
    }

    // block name -> current entity id
    std::unordered_map<std::string, int> nameToEntity;
    for (int e : reg.blockPalette) {
        auto nameIt = reg.names.find(e);
        if (nameIt != reg.names.end()) nameToEntity[nameIt->second] = e;
    }

    // palette index -> entity id (index 0 = empty)
    std::vector<int> paletteToEntity{ NULL_ENTITY };

    for (int i = 0; i < paletteSize; ++i) {
        if (!std::getline(inFile, line)) {
            Log::error("World", "Unexpected end of file in palette of: {}", sourcePath);
            return false;
        }
        if (!line.empty() && line.back() == '\r') line.pop_back();

        auto it = nameToEntity.find(line);
        if (it == nameToEntity.end()) {
            Log::warn("World", "Unknown block '{}' in palette - those blocks will be skipped.", line);
            paletteToEntity.push_back(NULL_ENTITY);
        }
        else {
            paletteToEntity.push_back(it->second);
        }
    }

    this->reg = &reg;

    int newBoundX = bx, newBoundY = by, newBoundZ = bz;
    std::vector<int> newBlocks(newBoundX * newBoundY * newBoundZ, 0);

    bool truncated = false;

    for (int x = 0; x < newBoundX && !truncated; ++x) {
        for (int y = 0; y < newBoundY && !truncated; ++y) {
            for (int z = 0; z < newBoundZ; ++z) {
                if (!std::getline(inFile, line)) {
                    Log::error("World", "Unexpected end of file while importing: {} (missing block data at {}, {}, {})",
                        sourcePath, x, y, z);
                    truncated = true;
                    break;
                }

                std::stringstream ss(line);
                int idxInPalette = 0;
                if (!(ss >> idxInPalette)) {
                    Log::error("World", "Malformed block entry in: {} at ({}, {}, {})",
                        sourcePath, x, y, z);
                    truncated = true;
                    break;
                }

                // translate the palette index into a current entity id
                int e = (idxInPalette >= 0 && idxInPalette < (int)paletteToEntity.size())
                    ? paletteToEntity[idxInPalette]
                    : NULL_ENTITY;

                if (e == NULL_ENTITY) continue;

                if (!reg.materials.count(e)) {
                    Log::warn("World", "Palette entity {} at ({}, {}, {}) has no material - skipping block.",
                        e, x, y, z);
                    continue;
                }

                newBlocks[x * newBoundY * newBoundZ + y * newBoundZ + z] = e;
            }
        }
    }

    if (truncated) {
        Log::error("World", "Import failed: {} is corrupted or truncated.", sourcePath);
        return false;
    }

    boundx = newBoundX;
    boundy = newBoundY;
    boundz = newBoundZ;
    blocks = std::move(newBlocks);

    inFile.close();

    Log::info("World", "Successfully imported world from: {}", sourcePath);
    return true;
}

// Opaque only
void World::collectInstancedRenderItems(std::vector<InstancedRenderItem>& out, const glm::mat4& parentTransform) const {
    std::unordered_map<int, std::vector<glm::vec3>> opaqueGrouped;

    for (int x = 0; x < boundx; ++x) {
        for (int y = 0; y < boundy; ++y) {
            for (int z = 0; z < boundz; ++z) {
                glm::vec3 pos(x, y, z);
                int e = blocks[getIndex(pos)];

                if (e == NULL_ENTITY) continue;

                if (reg && reg->materials.count(e)) {
                    if (reg->materials[e].mode != RenderMode::Transparent) {
                        opaqueGrouped[e].push_back(pos);
                    }
                }
            }
        }
    }

    for (auto& [e, positions] : opaqueGrouped) {
        std::vector<glm::vec3> transformedPositions;
        transformedPositions.reserve(positions.size());

        for (const auto& pos : positions) {
            glm::vec3 worldPos = glm::vec3(parentTransform * glm::vec4(blockCenter(pos), 1.0f));
            transformedPositions.push_back(worldPos);
        }

        out.push_back({ e, std::move(transformedPositions) });
    }
}

// Transparent only
void World::collectRenderItems(std::vector<RenderItem>& out, const glm::mat4& parentTransform) const {
    for (int x = 0; x < boundx; ++x) {
        for (int y = 0; y < boundy; ++y) {
            for (int z = 0; z < boundz; ++z) {
                glm::vec3 pos(x, y, z);
                int e = blocks[getIndex(pos)];

                if (e == NULL_ENTITY) continue;

                if (reg && reg->materials.count(e)) {
                    if (reg->materials[e].mode == RenderMode::Transparent) {
                        glm::vec3 worldPos = glm::vec3(parentTransform * glm::vec4(blockCenter(pos), 1.0f));
                        glm::mat4 model(parentTransform);
                        model[3] = glm::vec4(worldPos, 1.0f);
                        out.push_back({ e, model });
                    }
                }
            }
        }
    }
}