#include "app/window.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <assimp/version.h>

#include "core/settings.h"
#include "diagnostics/log.h"

GLFWwindow* initOpenGL()
{
    glfwSetErrorCallback([](int error, const char* description) {
        Log::error("GLFW", "Error {}: {}", error, description ? description : "Unknown");
        });

    Log::info("Init", "Starting GLFW init...");

    if (!glfwInit())
    {
        Log::error("GLFW", "Failed to initialize GLFW");
        return nullptr;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    Log::info("Init", "Creating window...");
    GLFWwindow* window = glfwCreateWindow(engineSettings.screenWidth, engineSettings.screenHeight, "LearnOpenGL", NULL, NULL);
    if (!window)
    {
        Log::error("GLFW", "Failed to create GLFW window");
        glfwTerminate();
        return nullptr;
    }

    glfwMakeContextCurrent(window);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    Log::info("Init", "Loading GLAD...");
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        Log::error("GLAD", "Failed to initialize GLAD");
        return nullptr;
    }

    const char* glVersion = (const char*)glGetString(GL_VERSION);
    const char* glRenderer = (const char*)glGetString(GL_RENDERER);
    Log::info("OpenGL", "Version: {}", glVersion ? glVersion : "NULL");
    Log::info("OpenGL", "Renderer: {}", glRenderer ? glRenderer : "NULL");

    Log::info("Assimp", "Runtime Binary Version: {}.{}.{}",
        aiGetVersionMajor(),
        aiGetVersionMinor(),
        aiGetVersionRevision());

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_STENCIL_TEST);
    glEnable(GL_BLEND);
    glEnable(GL_CULL_FACE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    return window;
}