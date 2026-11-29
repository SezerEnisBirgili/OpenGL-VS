#include "renderer/registry.h"
#include "renderer/modelLoader.h"

int Registry::loadModel(std::string path)
{
    const std::string key = makeKey(ResourceType::Model, path);

    if (auto it = paths.find(key); it != paths.end())
        return it->second;

    ModelLoader loader(*this, path);
    Model* loaded = loader.loadModel();
    if (!loaded)
        return -1;

    unpack(path, *loaded);

    return pathToId(key);
}

std::vector<ModelNode*> Registry::unpack(const std::string& path, const Model& src)
{
    std::vector<ModelNode*> result;
    result.reserve(src.nodes.size());

    // registry-owned model: directory plus nodes that point at registry meshes
    Model dst;
    dst.directory = src.directory;
    dst.nodes.reserve(src.nodes.size());

    for (size_t i = 0; i < src.nodes.size(); i++)
    {
        ModelNode node = src.nodes[i]; // copy

        // mesh: copy into registry, repoint node at the registry's copy
        if (node.mesh)
        {
            // "#node" keeps these keys from colliding with the loader's per-assimp-mesh keys
            const std::string meshKey = makeKey(ResourceType::Mesh, path + "#node", (unsigned)i);

            auto it = meshes.find(meshKey);
            if (it == meshes.end())
                it = meshes.emplace(meshKey, *node.mesh).first;

            node.mesh = &it->second;
        }

        // material
        const std::string matKey = makeKey(ResourceType::Material, path, (unsigned)i);
        materials[matKey] = node.material;

        // node (overwritten if the same path is unpacked again)
        const std::string nodeKey = makeKey(ResourceType::ModelNode, path, (unsigned)i);
        ModelNode& stored = modelNodes[nodeKey] = node;

        dst.nodes.push_back(node);
        result.push_back(&stored);
    }

    models[makeKey(ResourceType::Model, path)] = std::move(dst);

    return result;
}

Mesh* Registry::add(const std::string& key, const Mesh& mesh)
{
    return &(meshes[key] = mesh);
}

Model* Registry::add(const std::string& key, const Model& model)
{
    return &(models[key] = model);
}

Mesh* Registry::getMesh(const std::string& key)
{
    auto it = meshes.find(key);
    return it != meshes.end() ? &it->second : nullptr;
}

Model* Registry::getModel(const std::string& key)
{
    auto it = models.find(key);
    return it != models.end() ? &it->second : nullptr;
}

Shader* Registry::getShader(const std::string& key)
{
    auto it = shaders.find(key);
    return it != shaders.end() ? &it->second : nullptr;
}

ModelNode* Registry::getNode(const std::string& key)
{
    auto it = modelNodes.find(key);
    return it != modelNodes.end() ? &it->second : nullptr;
}

Model* Registry::model(int id)
{
    auto it = idToKey.find(id);
    return it != idToKey.end() ? getModel(it->second) : nullptr;
}

Shader* Registry::shader(int id)
{
    auto it = idToKey.find(id);
    return it != idToKey.end() ? getShader(it->second) : nullptr;
}

bool Registry::contains(const std::string& key, const Mesh&)
{
    return meshes.find(key) != meshes.end();
}

std::string Registry::makeKey(ResourceType type, std::string path, unsigned index)
{
    return std::to_string(static_cast<int>(type)) + ":" + path + ":" + std::to_string(index);
}

int Registry::pathToId(const std::string& key)
{
    if (auto it = paths.find(key); it != paths.end())
        return it->second;

    const int id = nextId++;
    paths[key] = id;
    idToKey[id] = key;
    return id;
}