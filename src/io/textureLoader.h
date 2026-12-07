#pragma once
#include <string>

class Registry;

unsigned int loadTexture(Registry& reg, const std::string& path,
    unsigned int filter = 1, bool genMipMaps = true);