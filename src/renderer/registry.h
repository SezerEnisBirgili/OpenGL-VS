#pragma once

#include <string>
#include <vector>
#include <unordered_map>

#include "renderer/shader.h"
#include "renderer/mesh.h"
#include "renderer/model.h"
#include "renderer/material.h"

enum class ResourceType { Model, Mesh, Material, ModelNode };

class Registry {
public:
    // Loads a model file (once per path), unpacks it into the registry, returns its id (-1 on failure)
    int loadModel(std::string path);

    // Copies every node of src (and its mesh and material) into the registry.
    // Returns the registry-owned nodes in original order, so node.parent indices still match.
    std::vector<ModelNode*> unpack(const std::string& path, const Model& src);

    Mesh* add(const std::string& key, const Mesh& mesh);
    Model* add(const std::string& key, const Model& model);

    Mesh* getMesh(const std::string& key);
    Model* getModel(const std::string& key);
    Shader* getShader(const std::string& key);
    ModelNode* getNode(const std::string& key);

    Model* model(int id);
    Shader* shader(int id);

    bool contains(const std::string& key, const Mesh& mesh);
    std::string makeKey(ResourceType type, std::string path, unsigned index = 0);

private:
    int nextId = 0;

    std::unordered_map<std::string, int> paths;
    std::unordered_map<int, std::string> idToKey;

    std::unordered_map<std::string, Model> models;
    std::unordered_map<std::string, Mesh> meshes;
    std::unordered_map<std::string, Shader> shaders;
    std::unordered_map<std::string, Material> materials;
    std::unordered_map<std::string, ModelNode> modelNodes;

    int pathToId(const std::string& key);
};