#pragma once

#include <string>

class Registry;
class Player;

struct SceneHandles {
    int world = 0;
    int dirLight = 0;
    int lamp = 0;
};

SceneHandles buildScene(Registry& registry, Player& player, const std::string& worldFile);