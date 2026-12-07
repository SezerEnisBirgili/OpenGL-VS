#pragma once
#include <string>

// ASSET_DIR is defined in CMakeLists.txt and ends with '/'
namespace paths {
    inline const std::string TEXTURE_DIR = std::string(ASSET_DIR) + "textures/";
    inline const std::string SHADER_DIR = std::string(ASSET_DIR) + "shaders/";
    inline const std::string MODEL_DIR = std::string(ASSET_DIR) + "models/";
    inline const std::string WORLD_DIR = std::string(ASSET_DIR) + "worlds/";
}