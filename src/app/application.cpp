#include "app/application.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "app/window.h"
#include "core/paths.h"
#include "diagnostics/log.h"

bool Application::init()
{
    Log::info("App", "Asset directory: {}", ASSET_DIR);

    window = initOpenGL();
    if (!window)
    {
        Log::error("App", "Failed to initialize OpenGL window");
        return false;
    }

    ui.init(window);

    engine = std::make_unique<Engine>();

    Player& player = engine->getPlayer();

    // starting camera position
    player.setCamera(Camera(glm::vec3(1.0f, 1.0f, -3.0f), glm::vec3(0.0f, 1.0f, 0.0f), 90.0f, 0.0f));

    engine->getInputManager().setupCallbacks(window);

    scene = buildScene(engine->getRegistry(), player, ui.worldFile());

    ui.buildBlockPalette(engine->getRegistry());
    if (!ui.palette().empty())
        player.changeSelectedBlock(ui.palette().front().entity);

    Log::info("App", "Entering render loop...");
    return true;
}

bool Application::running() const
{
    return window && !glfwWindowShouldClose(window);
}

void Application::frame()
{
    float deltaTime = counter.tick();
    float currentFrame = static_cast<float>(counter.getEndTime());
    float averageFps = static_cast<float>(counter.getAverageFps());
    float averageMs = static_cast<float>(counter.getAverageMs());

    glfwPollEvents();
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glStencilMask(0xFF);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    Player& player = engine->getPlayer();

    engine->getInputManager().processInput(window, deltaTime);

    player.updateCamera(deltaTime);

    glm::vec3 hitBlockPos;
    player.lookingAtBlock(hitBlockPos);

    engine->update(currentFrame, deltaTime);
    engine->render();

    UIContext uiCtx{ engine->getRegistry(), player, scene.world, scene.dirLight, scene.lamp, paths::WORLD_DIR, deltaTime, currentFrame, averageFps, averageMs};
    ui.render(uiCtx);

    glfwSwapBuffers(window);
}

Application::~Application()
{
    if (!window) return;

    engine.reset();   // frees GL buffers/shaders while the context still exists
    ui.shutdown();
    glfwTerminate();
}