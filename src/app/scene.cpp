#include "app/scene.h"

#include <iostream>
#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include "core/paths.h"
#include "core/settings.h"
#include "renderer/vertexData.h"
#include "ecs/registry.h"
#include "ecs/scripts.h"
#include "builders/entityBuilder.h"
#include "builders/worldBuilder.h"
#include "gameplay/player.h"
#include "world/world.h"
#include "io/AssimpImporter.h"
#include "io/textureLoader.h"

using paths::TEXTURE_DIR;
using paths::SHADER_DIR;
using paths::MODEL_DIR;
using paths::WORLD_DIR;

namespace {

    const glm::quat IDENTITY_ROT(1.0f, 0.0f, 0.0f, 0.0f);

    struct Textures {
        unsigned int fallbackDiffuse, fallbackSpecular;
        unsigned int lamp, world, sun, moon, grass, white;
        int colored[16];
    };

    struct Meshes {
        int cube, earth, square;
    };

    const std::vector<std::string> COLOR_NAMES = {
        "white", "orange", "magenta", "light_blue", "yellow", "lime", "pink", "gray",
        "light_gray", "cyan", "purple", "blue", "brown", "green", "red", "black"
    };
    constexpr int COLORED_BLOCK_COUNT = 16;

    std::vector<Vertex> floatArrayToVertexVector(const float* data, int count)
    {
        std::vector<Vertex> vertices;
        int vertCount = count / 8;

        for (int i = 0; i < vertCount; i++)
        {
            Vertex v{};
            const float* base = data + i * 8;
            v.Position = { base[0], base[1], base[2] };
            v.Normal = { base[3], base[4], base[5] };
            v.TexCoords = { base[6], base[7] };
            vertices.push_back(v);
        }
        return vertices;
    }

    // -------------------------------------------------------------------------
    // Asset loading
    // -------------------------------------------------------------------------
    Textures loadTextures(Registry& registry)
    {
        std::cout << "Loading textures..." << std::endl;

        Textures t{};

        //-REQUIRED-: fallbacks must be loaded first (ids 1 and 2)
        t.fallbackDiffuse = loadTexture(registry, TEXTURE_DIR + "fallback/missing_texture.png", 0, true);
        t.fallbackSpecular = loadTexture(registry, TEXTURE_DIR + "fallback/missing_specular.png", 0, true);

        unsigned int container2 = loadTexture(registry, TEXTURE_DIR + "containers/container2.png", 1, true);
        unsigned int container2Specular = loadTexture(registry, TEXTURE_DIR + "containers/container2_specular.png", 1, true);
        t.lamp = loadTexture(registry, TEXTURE_DIR + "terrain/lamp.png", 0, true);
        t.world = loadTexture(registry, TEXTURE_DIR + "terrain/world.png", 0, true);
        t.sun = loadTexture(registry, TEXTURE_DIR + "terrain/sun.png", 0, true);
        t.moon = loadTexture(registry, TEXTURE_DIR + "terrain/moon.png", 0, true);
        t.grass = loadTexture(registry, TEXTURE_DIR + "terrain/grass.png", 1, true);
        t.white = loadTexture(registry, TEXTURE_DIR + "colors/white.png", 0, true);

        for (int i = 0; i < COLORED_BLOCK_COUNT; i++)
            t.colored[i] = loadTexture(registry, TEXTURE_DIR + "colors/" + COLOR_NAMES[i] + ".png", 0, true);

        if (!t.fallbackDiffuse || !t.fallbackSpecular || !container2 || !container2Specular ||
            !t.world || !t.sun || !t.moon)
        {
            std::cerr << "One or more textures failed to load, continuing with fallbacks." << std::endl;
        }

        return t;
    }

    Meshes registerMeshes(Registry& registry)
    {
        std::vector<Vertex> squareVerts = floatArrayToVertexVector(basicSquareVertices, (int)std::size(basicSquareVertices));
        std::vector<Vertex> cubeVerts = floatArrayToVertexVector(basicCubeVertices, (int)std::size(basicCubeVertices));
        std::vector<Vertex> earthVerts = floatArrayToVertexVector(basicCubeWrappedTextureVertices, (int)std::size(basicCubeWrappedTextureVertices));

        std::vector<unsigned int> squareIdx(std::begin(::squareIndices), std::end(::squareIndices));
        std::vector<unsigned int> cubeIdx(std::begin(::cubeIndices), std::end(::cubeIndices));

        Meshes m{};
        m.cube = registry.registerMesh(cubeVerts, cubeIdx, "cube");
        m.earth = registry.registerMesh(earthVerts, cubeIdx, "earth");
        m.square = registry.registerMesh(squareVerts, squareIdx, "square");
        return m;
    }

    // -------------------------------------------------------------------------
    // Scene pieces
    // -------------------------------------------------------------------------
    void setupMirrors(Registry& registry, int parent, const Meshes& m, int litShader, const Textures& t)
    {
        EntityBuilder::create(registry, "mirror", glm::vec3(29.9f, 3.0f, 13.0f),
            glm::angleAxis(glm::radians(-90.0f), glm::vec3(0.0f, 1.0f, 0.0f)),
            glm::vec3(4.0f, 3.0f, 1.0f), parent)
            .mirror(m.square, litShader, { .specularTexture = (int)t.fallbackSpecular });
    }

    void setupSolarSystem(Registry& registry, int parent, const Meshes& m, int litShader, const Textures& t)
    {
        int solarSystem = EntityBuilder::create(registry, "solarSystem", { 20.0f, 3.0f, 20.0f }, IDENTITY_ROT, glm::vec3(1.0f), parent);

        EntityBuilder::create(registry, "sun", { 0.0f, 0.0f, 0.0f }, IDENTITY_ROT, glm::vec3(1.0f), solarSystem)
            .renderable(m.cube, litShader, {
                .diffuseTexture = (int)t.sun, .specularTexture = (int)t.fallbackSpecular,
                .color = glm::vec3(1.0f), .emissive = 1.0f
                })
            .script(spinBehavior(0.2f))
            .pointLight({ .color = glm::vec3(1.0f), .intensity = 0.5f });

        int earth = EntityBuilder::create(registry, "earth", { 3.0f, 0.0f, 0.0f }, IDENTITY_ROT, glm::vec3(0.5f), solarSystem)
            .renderable(m.earth, litShader, {
                .diffuseTexture = (int)t.world, .specularTexture = (int)t.world,
                .color = { 0.2f, 0.4f, 0.9f }, .shininess = 16.0f
                })
            .script(earthOrbitBehavior(0.25f, 0.25f, 23.5f));

        EntityBuilder::create(registry, "moon", { 1.5f, 0.0f, 0.0f }, IDENTITY_ROT, glm::vec3(0.5f), earth)
            .renderable(m.cube, litShader, {
                .diffuseTexture = (int)t.moon, .specularTexture = (int)t.moon,
                .color = { 0.2f, 0.4f, 0.9f }, .shininess = 0.0f
                })
            .script(moonBehavior(1.0f));
    }

    void setupLights(Registry& registry, int parent, const Meshes& m, int litShader, const Textures& t,
        int& outDirLight, int& outLamp)
    {
        outLamp = EntityBuilder::create(registry, "lamp", glm::vec3(10.0f, 5.0f, 10.0f), IDENTITY_ROT, glm::vec3(1.0f), parent)
            .renderable(m.cube, litShader, {
                .diffuseTexture = (int)t.fallbackDiffuse, .specularTexture = (int)t.fallbackSpecular,
                .color = glm::vec3(1.0f), .shininess = 32.0f, .emissive = 1.0f
                })
            .pointLight({ .color = { 1.0f, 0.95f, 0.85f }, .intensity = 2.5f });

        outDirLight = EntityBuilder::create(registry, "dirLight", glm::vec3(0.0f), IDENTITY_ROT, glm::vec3(1.0f), parent)
            .dirLight({ .direction = glm::normalize(glm::vec3(0.5f, -1.5f, -0.8f)), .color = { 1.0f, 0.98f, 0.9f }, .intensity = 1.0f });
    }

    void setupVegetation(Registry& registry, int parent, const Meshes& m, int litShader, const Textures& t)
    {
        const glm::vec3 positions[] = {
            { 14.0f, 3.0f, 16.0f },{ 15.0f, 3.0f, 16.5f },{ 8.0f, 3.0f, 16.0f },{ 8.0f, 3.0f, 16.5f }
        };

        for (size_t i = 0; i < std::size(positions); ++i) {
            std::string name = "grass" + std::to_string(i + 1);
            EntityBuilder::create(registry, name, positions[i], IDENTITY_ROT, glm::vec3(2.0f), parent)
                .renderable(m.square, litShader, {
                    .isMasked = true,
                    .diffuseTexture = (int)t.grass, .specularTexture = (int)t.fallbackSpecular,
                    });
        }
    }

    // .mesh vs .renderable : .mesh doesnt add to renderables list
    // .block: like .renderable, but also registers this entity in the block palette
    void setupBlocks(Registry& registry, int parent, const Meshes& m, int litShader, const Textures& t, int outColored[])
    {
        EntityBuilder::create(registry, "Red Glass", glm::vec3(7.0f, 2.0f, 3.0f), IDENTITY_ROT, glm::vec3(1.0f), parent)
            .block(m.cube, litShader, {
                .isTransparent = true,
                .diffuseTexture = t.colored[14],
                .specularTexture = (int)t.fallbackSpecular,
                .alpha = 0.5f
                });

        EntityBuilder::create(registry, "simpleLamp", glm::vec3(15.0f, 5.0f, 15.0f), IDENTITY_ROT, glm::vec3(1.0f), parent)
            .block(m.cube, litShader, {
                .isTransparent = false,
                .diffuseTexture = (int)t.lamp,
                .specularTexture = (int)t.fallbackSpecular,
                .emissive = 0.75f,
                })
                .pointLight({ .color = { 1.0f, 0.95f, 0.85f }, .intensity = 0.5f });

        for (int i = 0; i < COLORED_BLOCK_COUNT; i++) {
            outColored[i] = EntityBuilder::create(registry, COLOR_NAMES[i] + " Block", glm::vec3(0.0f), IDENTITY_ROT, glm::vec3(1.0f), parent)
                .block(m.cube, litShader, {
                    .isTransparent = false,
                    .diffuseTexture = t.colored[i],
                    .specularTexture = (int)t.fallbackSpecular,
                    });
        }
    }

}

SceneHandles buildScene(Registry& registry, Player& player, const std::string& worldFile)
{
    SceneHandles h;

    Textures t = loadTextures(registry);

    int litShader = registry.registerShader(SHADER_DIR + "lit.vert", SHADER_DIR + "lit.frag");
    int worldShader = registry.registerShader(SHADER_DIR + "world.vert", SHADER_DIR + "lit.frag");
    int outlineShader = registry.registerOutlineShader(SHADER_DIR + "outline.vert", SHADER_DIR + "outline.frag");

    Meshes m = registerMeshes(registry);

    int root = EntityBuilder::create(registry, "root");

    AssimpImporter importer(registry, MODEL_DIR + "backpack/backpack.obj", litShader);
    importer.loadModel("backpack", { .position = { 0.0f, 5.0f, 0.0f } }, root);

    setupSolarSystem(registry, root, m, litShader, t);
    setupLights(registry, root, m, litShader, t, h.dirLight, h.lamp);
    setupVegetation(registry, root, m, litShader, t);

    int coloredBlockIds[COLORED_BLOCK_COUNT];
    setupBlocks(registry, root, m, litShader, t, coloredBlockIds);

    h.world = WorldBuilder::create(registry, "world", 64, 64, 64, worldShader, outlineShader)
        .platform(coloredBlockIds[13] /*green*/, 64, 64)
        .outlineColor(engineSettings.outlineColor);

    World& world = *registry.getWorld(h.world);
    player.setWorld(&world);
    world.importWorldFromPath(registry, WORLD_DIR + worldFile);
    world.createWall(coloredBlockIds[7] /*gray*/, glm::vec3(30.0f, 1.0f, 10.0f), 6, 4);

    setupMirrors(registry, root, m, litShader, t);

    return h;
}