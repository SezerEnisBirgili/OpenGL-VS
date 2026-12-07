#include "io/textureLoader.h"

#include <iostream>

#include "stb_image.h"
#include <glad/glad.h>

#include "ecs/registry.h"

unsigned int loadTexture(Registry& reg, const std::string& path, unsigned int filter, bool genMipMaps) {
    // Reuse an already-loaded texture for the same path instead of re-decoding it.
    auto it = reg.pathToEntity.find(path);
    if (it != reg.pathToEntity.end()) {
        return (unsigned int)reg.textures.at(it->second).textureId;
    }

    int width, height, channels;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 0);

    if (!data) {
        std::cerr << "Failed to load texture: " << path << " (" << stbi_failure_reason() << ")" << std::endl;
        return 0;
    }

    GLenum format = GL_RGB;
    if (channels == 1)      format = GL_RED;
    else if (channels == 3) format = GL_RGB;
    else if (channels == 4) format = GL_RGBA;

    unsigned int textureId;
    glGenTextures(1, &textureId);
    glBindTexture(GL_TEXTURE_2D, textureId);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);   // <-- prevents row-padding corruption on small/odd-width textures

    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);

    if (genMipMaps) {
        glGenerateMipmap(GL_TEXTURE_2D);
    }

    // filter: 0 = GL_NEAREST (crisp, blocky — good for tiny/flat swatches like fallback textures),
    //         1 = GL_LINEAR  (smooth — good for normal photographic/tiled textures)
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

    // Register into the registry so future calls with the same path are deduplicated,
    // and so addTexture()/entities can look it up as a proper TextureComponent later.
    int e = reg.create("texture:" + path);
    reg.textures[e] = { (int)textureId, path };
    reg.pathToEntity[path] = e;

    return textureId;
}