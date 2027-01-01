#pragma once

#include <functional>
#include <string>
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

constexpr int NULL_ENTITY = 0;

class Registry;

struct FrameBufferData {
    unsigned int fbo = 0;
    unsigned int texture = 0;
    unsigned int rbo = 0;
};

struct TransformComponent {
    glm::vec3 position{ 0.0f };
    glm::quat rotation{ 1.0f, 0.0f, 0.0f, 0.0f };
    glm::vec3 scale{ 1.0f };
};

enum class RenderMode : int {
    Opaque = 0,
    Transparent = 1,
    Mirror = 2,
    Reflective = 3,
    Masked = 4
};

enum class LightingMode : int {
    Phong = 0,
    Blinn = 1
};

struct MaterialComponent {

    glm::vec3 color = glm::vec3(1.0f);

    int        shader = 0;
    int        diffuseTexture = 0;
    int        specularTexture = 0;
    int        cubemap = 0;

    float      shininess = 32.0f;
    float      emissive = 0.0f;
    float      alphaCutoff = 0.5f;
    float      alpha = 1.0f;

    RenderMode mode = RenderMode::Opaque;
    LightingMode lightingMode = LightingMode::Blinn;

    bool       isAir = false;
};

struct PointLightComponent {
    glm::vec3 color{ 1.0f };
    float intensity{ 1.0f };
    float constant{ 1.0f };
    float linear{ 0.09f };
    float quadratic{ 0.032f };
};

struct DirLightComponent {
    glm::vec3 direction{ -0.2f, -1.0f, -0.3f };
    glm::vec3 color{ 1.0f };
    float intensity{ 1.0f };
};

struct HierarchyComponent {
    int parent = NULL_ENTITY;
    std::vector<int> children;
};

struct GpuPointLight {
    glm::vec3 position{ 0.0f };
    glm::vec3 color{ 1.0f };
    float intensity{ 1.0f };
    float constant{ 1.0f };
    float linear{ 0.09f };
    float quadratic{ 0.032f };
};

struct GpuDirLight {
    glm::vec3 direction{ -0.4f, -0.8f, -0.45f };
    glm::vec3 color{ 1.0f };
    float intensity{ 1.0f };
};

struct WorldMatrixComponent {
    glm::mat4 value{ 1.0f };
};


struct ShaderComponent {
    int ShaderId = 0;
};

struct MeshComponent {
    int MeshId = 0;
};

struct ScriptComponent {
    std::function<void(Registry&, int, float, float)> updateFn;
};

struct TextureComponent {
    int textureId = 0;
    std::string path = "";
};

struct CubemapComponent {
    int cubeTextureId = 0;
    std::string key = "";
};

struct WorldComponent {
    int worldId = 0;
    int shaderId = 0;
    int outlineShaderId = 0;
};