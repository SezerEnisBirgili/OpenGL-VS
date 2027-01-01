#pragma once

#include <functional>
#include <string>
#include <unordered_map>
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include "ecs/components.h"
#include "gameplay/camera.h"
#include "renderer/gl/mesh.h"
#include "renderer/gl/shader.h"
#include "renderer/gl/vertex.h"
#include "world/world.h"

class Registry {
public:
    Registry() = default;
    Registry(const Registry&) = delete;
    Registry& operator=(const Registry&) = delete;
    Registry(Registry&&) noexcept = default;
    Registry& operator=(Registry&&) noexcept = default;

    int getFallbackDiffuse() const;
    int getFallbackSpecular() const;

    int create(const std::string& name = "");

    int registerMesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices, std::string meshName);
    int registerShader(const std::string& vertexPath, const std::string& fragmentPath);
    int registerOutlineShader(const std::string& vertexPath, const std::string& fragmentPath);
    int registerWorld(int x, int y, int z);

    World&        getMutableWorld(int e);

    const World&  getWorld(int e) const;
    const World&  getWorldWithId(int w) const;
    int           getWorldShaderId(int e) const;
    int           getWorldId(int e) const;

    const Shader& getShader(int e) const;
    const Shader& getShaderWithId(int s) const;
    int           getShaderId(int e) const;

    const Shader& getOutlineShader(int e) const;
    const Shader& getOutlineShaderWithId(int s) const;
    int           getOutlineShaderId(int e) const;

    const Mesh&   getMesh(int e) const;
    const Mesh&   getMeshWithId(int m) const;
    int           getMeshId(int e) const;

    int getMeshIdByName(const std::string& name) const;

    glm::mat4 getMat4(const TransformComponent& t) const;

    std::unordered_map<int, World>                worldStorage;
    std::unordered_map<int, Mesh>                 meshStorage;
    std::unordered_map<int, Shader>               shaderStorage;
    std::unordered_map<int, Shader>               outlineShaderStorage;

    std::unordered_map<std::string, int>          meshCache;
    std::unordered_map<std::string, int>          shaderCache;
    std::unordered_map<std::string, int>          outlineShaderCache;

    std::unordered_map<int, TransformComponent>   transforms;
    std::unordered_map<int, WorldMatrixComponent> worldMatrices;
    std::unordered_map<int, WorldComponent>       worlds;
    std::unordered_map<int, HierarchyComponent>   hierarchy;
    std::unordered_map<int, MaterialComponent>    materials;
    std::unordered_map<int, MeshComponent>        meshes;
    std::unordered_map<int, ShaderComponent>      shaders;
    std::unordered_map<int, ShaderComponent>      outlineShaders;
    std::unordered_map<int, ScriptComponent>      scripts;
    std::unordered_map<int, TextureComponent>     textures;
    std::unordered_map<int, CubemapComponent>     cubemaps;
    std::unordered_map<int, PointLightComponent>  pointLights;
    std::unordered_map<int, DirLightComponent>    dirLights;
    std::unordered_map<int, std::string>          names;
    std::unordered_map<int, Camera>               cameras;
    std::unordered_map<int, FrameBufferData>      mirrorFramebuffers;

    std::unordered_map<std::string, int>          pathToEntity;

    std::vector<int> renderableEntities;
    std::vector<int> renderableWorlds;
    std::vector<int> blockPalette;

private:
    int nextOutlineShader = 1;
    int nextShader = 1;
    int nextWorld = 1;
    int nextMesh = 1;
    int nextEntity = 1;
    int fallbackDiffuse = 1;
    int fallbackSpecular = 2;
};

int spawnEntity(Registry& reg, const std::string& name, const TransformComponent& transform = TransformComponent{}, int parent = NULL_ENTITY);
void setParent(Registry& reg, int child, int parent);
int getParent(const Registry& reg, int entity);

void transformSystem(Registry& reg);
void transformEntity(Registry& reg, int e, const glm::mat4& parentWorld);
void scriptSystem(Registry& reg, float time, float dt);

void addRenderable(Registry& reg, int e, int meshId, int shader, MaterialComponent& material);
void addMirrorFrameBuffer(Registry& reg, int e);
void addMirror(Registry& reg, int e, int meshId, MaterialComponent material);
void addMesh(Registry& reg, int e, int meshId, MaterialComponent& material);
void addShader(Registry& reg, int e, int shader);
void addMaterial(Registry& reg, int e, const MaterialComponent& material);
void addBlock(Registry& reg, int e, int meshId, int shader, MaterialComponent& material);
void addWorld(Registry& reg, int e, int world, int shader, int outlineShader);
void addTexture(Registry& reg, int e, const std::string& path);
void addPointLight(Registry& reg, int e, const PointLightComponent& light = PointLightComponent{});
void addDirLight(Registry& reg, int e, const DirLightComponent& light = DirLightComponent{});
void addScript(Registry& reg, int e, std::function<void(Registry&, int, float, float)> fn);

glm::vec3 getEulerAngles(const TransformComponent& t);
void setEulerAngles(TransformComponent& t, const glm::vec3& degrees);
void rotateAroundAxis(TransformComponent& t, const glm::vec3& axis, float radians);
glm::mat4 composeMatrix(const TransformComponent& t);
