#pragma once
#include <string>
#include <vector>

class Registry;

unsigned int loadTexture(Registry& reg, const std::string& path, unsigned int filter = 1, bool genMipMaps = true);

unsigned int loadCubeMapTextures(Registry& reg, const std::vector<std::string>& faces, unsigned int filter, bool genMipMaps);