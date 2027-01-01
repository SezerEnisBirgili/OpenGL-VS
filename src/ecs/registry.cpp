#include "ecs/registry.h"

#include "core/paths.h"

#include "diagnostics/log.h"

#include "io/textureLoader.h"

#include "renderer/gl/frameBuffer.h"
#include "renderer/gl/shader.h"

#include <algorithm>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>


int Registry::getFallbackDiffuse() const { return fallbackDiffuse; }
int Registry::getFallbackSpecular() const { return fallbackSpecular; }

int Registry::create(const std::string& name) {
    int e = nextEntity++;
    names[e] = name;
    return e;
}

int Registry::registerMesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices, std::string meshName)
{
    // implement either hashing or file based cache
    if (auto it = meshCache.find(meshName); it != meshCache.end()) { return it->second; }

    int id = nextMesh++;
    meshStorage[id] = Mesh(vertices, indices);
    meshCache[meshName] = id;

    return id;
}

int Registry::registerShader(const std::string& vertexPath, const std::string& fragmentPath)
{
    const std::string key = vertexPath + " | " + fragmentPath;
    if (auto it = shaderCache.find(key); it != shaderCache.end())
        return it->second;

    const int id = nextShader++;
    shaderStorage.emplace(id, Shader(vertexPath.c_str(), fragmentPath.c_str()));
    shaderCache.emplace(key, id);

    return id;
}

int Registry::registerOutlineShader(const std::string& vertexPath, const std::string& fragmentPath)
{
    std::string combined = std::string(vertexPath) + " | " + std::string(fragmentPath);
    if (auto it = outlineShaderCache.find(combined); it != outlineShaderCache.end()) { return it->second; }

    int id = nextOutlineShader++;
    outlineShaderStorage[id] = Shader(vertexPath.c_str(), fragmentPath.c_str());
    outlineShaderCache[combined] = id;

    return id;
}

int Registry::registerWorld(int x, int y, int z)
{
    int id = nextWorld++;
    worldStorage[id] = World(this, x, y, z);
    return id;
}

World& Registry::getMutableWorld(int e) { return worldStorage.at(getWorldId(e)); }

const World& Registry::getWorld(int e) const { return worldStorage.at(getWorldId(e)); }
const World& Registry::getWorldWithId(int w) const { return worldStorage.at(w); }
int   Registry::getWorldShaderId(int e) const { return worlds.at(e).shaderId; }
int   Registry::getWorldId(int e) const { return worlds.at(e).worldId; }

const Shader& Registry::getShader(int e) const { return shaderStorage.at(getShaderId(e)); }
const Shader& Registry::getShaderWithId(int s) const { return shaderStorage.at(s); }
int   Registry::getShaderId(int e) const { return shaders.at(e).ShaderId; }

const Shader& Registry::getOutlineShader(int e) const       { return outlineShaderStorage.at(getOutlineShaderId(e)); }
const Shader& Registry::getOutlineShaderWithId(int s) const { return outlineShaderStorage.at(s); }
int   Registry::getOutlineShaderId(int e) const     { return outlineShaders.at(e).ShaderId; }

const Mesh& Registry::getMesh(int e) const { return meshStorage.at(getMeshId(e)); }
const Mesh& Registry::getMeshWithId(int m) const { return meshStorage.at(m); }
int   Registry::getMeshId(int e) const { return meshes.at(e).MeshId; }

int Registry::getMeshIdByName(const std::string& name) const {
    if (auto it = meshCache.find(name); it != meshCache.end()) { return it->second; }
    else { return -1; }
}

glm::mat4 Registry::getMat4(const TransformComponent& t) const {
    return glm::translate(glm::mat4(1.0f), t.position) * glm::mat4_cast(t.rotation) * glm::scale(glm::mat4(1.0f), t.scale);
}

// ==========================================
// Component Attachment
// ==========================================

void addMirrorFrameBuffer(Registry& reg, int e)
{
    FrameBufferData fb = createFrameBuffer();
    reg.mirrorFramebuffers[e] = fb;
    reg.materials[e].diffuseTexture = fb.texture;
}

void addMirror(Registry& reg, int e, int meshId, MaterialComponent material) {
    int mirrorShaderId = reg.registerShader(paths::SHADER_DIR + "lit.vert", paths::SHADER_DIR + "mirror.frag");
    material.mode = RenderMode::Mirror;

    addRenderable(reg, e, meshId, mirrorShaderId, material);
    addMirrorFrameBuffer(reg, e);
}

void addRenderable(Registry& reg, int e, int meshId, int shader, MaterialComponent& material) {
    addMesh(reg, e, meshId, material);
    addShader(reg, e, shader);
    addMaterial(reg, e, material);
    reg.renderableEntities.push_back(e);
}

void addMesh(Registry& reg, int e, int meshId, MaterialComponent& material) {
    if (material.diffuseTexture == 0) {
        Log::warn("RenderSystem", "Entity {} (mesh {}) has no diffuseTexture set - using fallback diffuse ({})", e, meshId, reg.getFallbackDiffuse());
        material.diffuseTexture = reg.getFallbackDiffuse();
    }

    if (material.specularTexture == 0) {
        Log::warn("RenderSystem", "Entity {} (mesh {}) has no specularTexture set - using fallback specular ({})", e, meshId, reg.getFallbackSpecular());
        material.specularTexture = reg.getFallbackSpecular();
    }

    reg.meshes[e] = { meshId };
}

void addShader(Registry& reg, int e, int shader) {
    reg.shaders[e] = { shader };
}

void addMaterial(Registry& reg, int e, const MaterialComponent& material) {
    reg.materials[e] = material;
}

void addBlock(Registry& reg, int e, int meshId, int shader, MaterialComponent& material) {
    addMesh(reg, e, meshId, material);
    addShader(reg, e, shader);
    addMaterial(reg, e, material);
    reg.blockPalette.push_back(e);
}

void addWorld(Registry& reg, int e, int world, int shader, int outlineShader) {
    reg.worlds[e] = { .worldId = world, .shaderId = shader, .outlineShaderId = outlineShader };
    reg.renderableWorlds.push_back(e);
}

void addTexture(Registry& reg, int e, const std::string& path) {
    unsigned int texId = loadTexture(reg, path);
    reg.textures[e] = { (int)texId, path };
    reg.pathToEntity[path] = e;
}

void addPointLight(Registry& reg, int e, const PointLightComponent& light) {
    reg.pointLights[e] = light;
}

void addDirLight(Registry& reg, int e, const DirLightComponent& light) {
    reg.dirLights[e] = light;
}

void addScript(Registry& reg, int e, std::function<void(Registry&, int, float, float)> fn) {
    reg.scripts[e].updateFn = fn;
}

// ==========================================
// Math Helpers
// ==========================================

glm::vec3 getEulerAngles(const TransformComponent& t) {
    return glm::degrees(glm::eulerAngles(t.rotation));
}

void setEulerAngles(TransformComponent& t, const glm::vec3& degrees) {
    t.rotation = glm::quat(glm::radians(degrees));
}

void rotateAroundAxis(TransformComponent& t, const glm::vec3& axis, float radians) {
    t.rotation = glm::angleAxis(radians, glm::normalize(axis)) * t.rotation;
}

glm::mat4 composeMatrix(const TransformComponent& t) {
    glm::mat4 m = glm::translate(glm::mat4(1.0f), t.position);
    m = m * glm::mat4_cast(t.rotation);
    m = glm::scale(m, t.scale);
    return m;
}

// ==========================================
// Entity / Hierarchy
// ==========================================

int spawnEntity(Registry& reg, const std::string& name, const TransformComponent& transform, int parent) {
    int e = reg.create(name);
    reg.transforms[e] = transform;
    reg.hierarchy[e] = { parent,{} };

    if (parent != NULL_ENTITY) {
        reg.hierarchy[parent].children.push_back(e);
    }
    return e;
}

void setParent(Registry& reg, int child, int parent) {
    HierarchyComponent& childHierarchy = reg.hierarchy[child];

    if (childHierarchy.parent != NULL_ENTITY) {
        auto& oldSiblings = reg.hierarchy[childHierarchy.parent].children;
        oldSiblings.erase(std::remove(oldSiblings.begin(), oldSiblings.end(), child), oldSiblings.end());
    }

    childHierarchy.parent = parent;
    if (parent != NULL_ENTITY) {
        reg.hierarchy[parent].children.push_back(child);
    }
}

int getParent(const Registry& reg, int entity) {
    auto it = reg.hierarchy.find(entity);
    if (it != reg.hierarchy.end()) {
        return it->second.parent;
    }
    return NULL_ENTITY;
}

// ==========================================
// Transform & Script Systems
// ==========================================

void transformEntity(Registry& reg, int e, const glm::mat4& parentWorld) {
    glm::mat4 local = composeMatrix(reg.transforms[e]);
    glm::mat4 world = parentWorld * local;
    reg.worldMatrices[e].value = world;

    auto it = reg.hierarchy.find(e);
    if (it != reg.hierarchy.end()) {
        for (int child : it->second.children) {
            transformEntity(reg, child, world);
        }
    }
}

void transformSystem(Registry& reg) {
    for (const auto& [e, hierarchyComp] : reg.hierarchy) {
        if (hierarchyComp.parent == NULL_ENTITY) {
            transformEntity(reg, e, glm::mat4(1.0f));
        }
    }
}

void scriptSystem(Registry& reg, float time, float dt) {
    for (auto& [entity, script] : reg.scripts) {
        if (script.updateFn) {
            script.updateFn(reg, entity, time, dt);
        }
    }
}