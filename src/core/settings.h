#pragma once

#include <cstddef>

#include <glm/gtc/matrix_transform.hpp>

#include "ecs/components.h"

struct EngineSettings
{
    // Screen dimensions
    unsigned int screenWidth = 1920;
    unsigned int screenHeight = 1080;

    // Projection settings
    float fov = 45.0f;
    float nearPlane = 0.1f;
    float farPlane = 100.0f;

    // Mouse state
    float lastX = 400.0f;
    float lastY = 300.0f;
    bool  firstMouse = true;

    // Toggle Flags
    bool menuOpen = false;
    bool ctrlPressedLastFrame = false;

    // outline 
    glm::vec3 outlineColor = glm::vec3(1.0f);

    glm::mat4 getProjectionMatrix() const { return glm::perspective(glm::radians(fov), (float)screenWidth / screenHeight, nearPlane, farPlane); }

    // VFX

    bool enableGreyscale = false;
    bool enableSharpen = false;
    bool enableInverse = false;

    bool enableGammaCorrection = true;
    float gammaOffset = 0.0f;

    bool msaaEnabled = true;
};

struct GlobalLightSettings {

    // IF CHANGED ALSO CHANGE IN MAIN SHADER
    static constexpr std::size_t MAX_DIR_LIGHTS = 4;
    static constexpr std::size_t MAX_POINT_LIGHTS = 16;

    static constexpr std::size_t SHADOW_WIDTH = 1024;
    static constexpr std::size_t SHADOW_HEIGHT = 1024;
    static constexpr float SHADOW_NEAR_PLANE = 1.0f;
    static constexpr float SHADOW_FAR_PLANE = 7.5f;

    LightingMode lightingMode = LightingMode::Blinn;
    float ambientStrength = 0.1f;
    glm::vec3 ambientColor = glm::vec3(1.0f);
    bool dirLightEnabled = true;
    bool pointLightsEnabled = true;

};

struct DebugSettings {
    bool cullFace = true;
    bool wireframe = false;
    bool showFaceColors = false; // green = front, red = back
};

struct EnvironmentSettings {
    unsigned int skyboxCubemap = 0;
};

inline EngineSettings engineSettings;
inline GlobalLightSettings lightSettings;
inline DebugSettings debugSettings;
inline EnvironmentSettings environmentSettings;