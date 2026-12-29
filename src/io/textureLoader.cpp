#include "io/textureLoader.h"

#include "stb_image.h"
#include <glad/glad.h>
#include <string>

#include "diagnostics/log.h"
#include "ecs/registry.h"

std::string makeCubemapKey(const std::vector<std::string>& faces) {
    std::string key;
    for (const auto& f : faces) {
        key += f;
        key += '|';
    }
    return key;
}

unsigned int loadTexture(Registry& reg, const std::string& path, unsigned int filter, bool genMipMaps) 
{
    // Reuse texture
    auto it = reg.pathToEntity.find(path);
    if (it != reg.pathToEntity.end()) {
        return (unsigned int)reg.textures.at(it->second).textureId;
    }

    // Always load as RGBA, no channel handling
    int width, height, channels;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 4);

    if (!data) {
        Log::error("Texture", "Failed to load texture: {} ({})", path, stbi_failure_reason());
        return 0;
    }

    unsigned int textureId;
    glGenTextures(1, &textureId);
    glBindTexture(GL_TEXTURE_2D, textureId);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);

    if (genMipMaps) {
        glGenerateMipmap(GL_TEXTURE_2D);
    }

    // filter: 0 = GL_NEAREST
    //         1 = GL_LINEAR
    GLint magFilter = (filter == 0) ? GL_NEAREST : GL_LINEAR;
    GLint minFilter;
    if (genMipMaps)
        minFilter = (filter == 0) ? GL_NEAREST_MIPMAP_NEAREST : GL_LINEAR_MIPMAP_LINEAR;
    else
        minFilter = magFilter;

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, magFilter);

    glBindTexture(GL_TEXTURE_2D, 0);
    stbi_image_free(data);

    // Register for deduplication
    int e = reg.create("texture:" + path);
    reg.textures[e] = { (int)textureId, path };
    reg.pathToEntity[path] = e;

    return textureId;
}

unsigned int loadCubeMapTextures(Registry& reg, const std::vector<std::string>& faces, unsigned int filter, bool genMipMaps) 
{

    stbi_set_flip_vertically_on_load(false);

    if (faces.size() != 6) {
        Log::error("Texture", "Cubemap requires exactly 6 faces, got {}", faces.size());
        return 0;
    }

    // Reuse texture
    std::string key = makeCubemapKey(faces);
    auto it = reg.pathToEntity.find(key);
    if (it != reg.pathToEntity.end()) 
    {
        Log::info("Texture", "Reusing Cubemap texture with key {}", key);
        return (unsigned int)reg.cubemaps.at(it->second).cubeTextureId;
    }

    unsigned int cubeTextureId;
    glGenTextures(1, &cubeTextureId);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cubeTextureId);

    // cubemap must have only 6 faces
    for (int i = 0; i < 6; ++i) 
    {
        int width, height, channels;
        unsigned char* data = stbi_load(faces[i].c_str(), &width, &height, &channels, 4);

        if (!data) {
            Log::error("Texture", "Failed to load texture: {} ({})", faces[i], stbi_failure_reason());
            glDeleteTextures(1, &cubeTextureId);
            return 0;
        }
        
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_SRGB8_ALPHA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        stbi_image_free(data);
    }

    if (genMipMaps) {
        glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
    }

    // filter: 0 = GL_NEAREST, 1 = GL_LINEAR
    GLint magFilter = (filter == 0) ? GL_NEAREST : GL_LINEAR;
    GLint minFilter;
    if (genMipMaps)
        minFilter = (filter == 0) ? GL_NEAREST_MIPMAP_NEAREST : GL_LINEAR_MIPMAP_LINEAR;
    else
        minFilter = magFilter;

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, minFilter);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, magFilter);

    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

    // Register for deduplication
    int e = reg.create("cubemap:" + key);
    reg.cubemaps[e] = { (int)cubeTextureId, key };
    reg.pathToEntity[key] = e;

    return cubeTextureId;
}