#pragma once

#include <functional>
#include <string>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include "entities/registry.h"

struct EntityBuilder {
    Registry& reg;
    int id;

    static EntityBuilder create(Registry& reg, const std::string& name, glm::vec3 pos = glm::vec3(0.0f), glm::quat rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f), glm::vec3 scale = glm::vec3(1.0f), int parent = NULL_ENTITY);
    EntityBuilder& renderable(int meshId, int s, MaterialComponent mat = {});
    EntityBuilder& mirror(int meshId, int s, MaterialComponent mat = {});
    EntityBuilder& mesh(int meshId, int s, MaterialComponent mat = {});
    EntityBuilder& block(int meshId, int s, MaterialComponent mat = {});
    EntityBuilder& script(std::function<void(Registry&, int, float, float)> func);
    EntityBuilder& pointLight(PointLightComponent light);
    EntityBuilder& dirLight(DirLightComponent light);

    operator int() const { return id; }
};