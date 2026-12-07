#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/norm.hpp>

#include <algorithm>
#include <vector>
#include <unordered_map>
#include <string>
#include <functional>
#include <iostream>
#include <map>

#include "components.h"
#include "stb_image.h"
#include "renderer/mesh.h"
#include "renderer/shader.h"
#include "core/settings.h"
#include "world/world.h"



// Forward Declarations
class Mesh;
class Shader;
class World;
class Player;
class Camera;
class Registry;