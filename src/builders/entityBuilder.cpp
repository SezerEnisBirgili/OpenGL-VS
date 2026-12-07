#include "entityBuilder.h"

EntityBuilder EntityBuilder::create(Registry& reg, const std::string& name, glm::vec3 pos, glm::quat rotation, glm::vec3 scale, int parent) {
    TransformComponent t{ .position = pos, .rotation = rotation, .scale = scale };
    return EntityBuilder{ reg, spawnEntity(reg, name, t, parent) };
}

EntityBuilder& EntityBuilder::mirror(int meshId, int s, MaterialComponent mat) {
    mat.isReflective = true;
    addMirror(reg, id, meshId, s, mat);
    return *this;
}

EntityBuilder& EntityBuilder::renderable(int meshId, int s, MaterialComponent mat) {
    addRenderable(reg, id, meshId, s, mat);
    return *this;
}

EntityBuilder& EntityBuilder::mesh(int meshId, int s, MaterialComponent mat) {
    addMesh(reg, id, meshId, mat);
    addShader(reg, id, s);
    addMaterial(reg, id, mat);
    return *this;
}

EntityBuilder& EntityBuilder::block(int meshId, int s, MaterialComponent mat) {
    addBlock(reg, id, meshId, s, mat);
    return *this;
}

EntityBuilder& EntityBuilder::script(std::function<void(Registry&, int, float, float)> func) {
    addScript(reg, id, func);
    return *this;
}

EntityBuilder& EntityBuilder::pointLight(PointLightComponent light) {
    addPointLight(reg, id, light);
    return *this;
}

EntityBuilder& EntityBuilder::dirLight(DirLightComponent light) {
    addDirLight(reg, id, light);
    return *this;
}