#include "ui/menu.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/type_ptr.hpp>

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include "core/settings.h"
#include "diagnostics/log.h"
#include "app/input.h"
#include "world/world.h"

#include <cstdint>

void ImguiMenu::init(GLFWwindow* window)
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    int fbWidth, fbHeight;
    glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
    io.DisplayFramebufferScale = ImVec2((float)fbWidth / engineSettings.screenWidth, (float)fbHeight / engineSettings.screenHeight);
    glViewport(0, 0, fbWidth, fbHeight);
}

void ImguiMenu::shutdown()
{
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

void ImguiMenu::buildBlockPalette(Registry& reg)
{
    blockPalette.clear();

    for (int e : reg.blockPalette)
    {
        auto matIt = reg.materials.find(e);
        if (matIt == reg.materials.end()) continue;
        if (matIt->second.isAir) continue;

        std::string name = reg.names.count(e) ? reg.names.at(e) : ("entity_" + std::to_string(e));
        blockPalette.push_back({ e, name, (unsigned int)matIt->second.diffuseTexture });
    }

    Log::info("ImGui", "Found {} block entities", blockPalette.size());
}

// ---------------------------------------------------------------------------
// Frame
// ---------------------------------------------------------------------------
void ImguiMenu::render(UIContext& ctx)
{
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    drawCrosshair();

    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Once);
    ImGui::SetNextWindowSize(ImVec2(350.0f, (float)engineSettings.screenHeight - 20.0f), ImGuiCond_Once);
    ImGui::Begin("Controls", nullptr, ImGuiWindowFlags_AlwaysVerticalScrollbar);

    drawFrameInfo(ctx);
    drawCameraSection(ctx);
    drawWorldIO(ctx);
    drawLighting(ctx);
    drawVFX(ctx);
    drawAA(ctx);
    drawWorldSettings(ctx);
    drawBlockPalette(ctx);
    drawCullingDebug();

    ImGui::End();

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

// ---------------------------------------------------------------------------
// Sections
// ---------------------------------------------------------------------------
void ImguiMenu::drawCrosshair()
{
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 c(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f);
    const float size = 10.0f, thickness = 2.0f;
    const ImU32 color = IM_COL32(255, 255, 255, 220);

    ImDrawList* dl = ImGui::GetForegroundDrawList();
    dl->AddLine(ImVec2(c.x - size, c.y), ImVec2(c.x + size, c.y), color, thickness);
    dl->AddLine(ImVec2(c.x, c.y - size), ImVec2(c.x, c.y + size), color, thickness);
}

const char* const mouseStateArr[] = { "FREE" };
MouseState mouseState = MouseState::FREE;

void ImguiMenu::drawCameraSection(UIContext& ctx)
{
    const Camera& camera = ctx.player.getCamera();

    int selected = (int)mouseState;
    if (ImGui::Combo("Mouse Mode", &selected, mouseStateArr, IM_ARRAYSIZE(mouseStateArr)))
        mouseState = (MouseState)selected;

    glm::vec3 position = camera.Position;
    if (ImGui::InputFloat3("Camera Position", glm::value_ptr(position)))
        ctx.player.setCameraPosition(position);

    glm::vec3 direction = camera.Front;
    ImGui::InputFloat3("Camera Direction", glm::value_ptr(direction), "%.3f", ImGuiInputTextFlags_ReadOnly);
}

void ImguiMenu::drawWorldIO(UIContext& ctx)
{
    World& world = ctx.reg.getMutableWorld(ctx.worldEntity);
    std::string fullPath = ctx.worldDir + worldFileBuf;

    if (ImGui::Button("Export World")) {
        if (world.exportWorldToPath(fullPath))
            Log::info("WorldIO", "World exported to {}", fullPath);
        else
            Log::error("WorldIO", "World export failed for {}", fullPath);
    }

    ImGui::SameLine();

    if (ImGui::Button("Import World")) {
        if (world.importWorldFromPath(ctx.reg, fullPath))
        {
            ctx.player.setWorld(world);
            Log::info("WorldIO", "World imported from {}", fullPath);
        }
        else
        {
            Log::error("WorldIO", "World import failed for {}", fullPath);
        }
    }
}
const char* const lightingModeStateArr[] = { "PHONG", "BLINN" };

void ImguiMenu::drawLighting(UIContext& ctx)
{
    if (!ImGui::CollapsingHeader("Lighting", ImGuiTreeNodeFlags_DefaultOpen))
        return;

    int selected = static_cast<int>(lightSettings.lightingMode);
    if (ImGui::Combo("Lighting Mode", &selected, lightingModeStateArr, IM_ARRAYSIZE(lightingModeStateArr)))
    {
        lightSettings.lightingMode = static_cast<LightingMode>(selected);
    }

    Registry& reg = ctx.reg;

    ImGui::SliderFloat("Ambient Strength", &lightSettings.ambientStrength, 0.0f, 1.0f);
    ImGui::ColorEdit3("Ambient Color", glm::value_ptr(lightSettings.ambientColor));
    ImGui::Checkbox("Directional Light Enabled", &lightSettings.dirLightEnabled);
    ImGui::Checkbox("Point Lights Enabled", &lightSettings.pointLightsEnabled);

    ImGui::Separator();
    ImGui::Text("Sun");
    if (reg.dirLights.count(ctx.dirLight)) {
        auto& light = reg.dirLights[ctx.dirLight];
        if (ImGui::SliderFloat3("Sun Direction", glm::value_ptr(light.direction), -1.0f, 1.0f)) {
            if (glm::length(light.direction) > 0.0001f)
                light.direction = glm::normalize(light.direction);
        }
        ImGui::ColorEdit3("Sun Color", glm::value_ptr(light.color));
        ImGui::SliderFloat("Sun Intensity", &light.intensity, 0.0f, 5.0f);
    }

    ImGui::Separator();
    ImGui::Text("Lamp");
    if (reg.pointLights.count(ctx.lamp)) {
        auto& lamp = reg.pointLights[ctx.lamp];
        ImGui::ColorEdit3("Lamp Color", glm::value_ptr(lamp.color));
        ImGui::SliderFloat("Lamp Intensity", &lamp.intensity, 0.0f, 10.0f);
        ImGui::SliderFloat("Lamp Linear", &lamp.linear, 0.0f, 1.0f);
        ImGui::SliderFloat("Lamp Quadratic", &lamp.quadratic, 0.0f, 2.0f);
    }
    if (reg.materials.count(ctx.lamp)) {
        ImGui::SliderFloat("Lamp Emissive", &reg.materials[ctx.lamp].emissive, 0.0f, 1.0f);
    }
}

void ImguiMenu::drawVFX(UIContext& ctx)
{
    if (!ImGui::CollapsingHeader("VFX", ImGuiTreeNodeFlags_DefaultOpen)) return;

    ImGui::Checkbox("Greyscale", &engineSettings.enableGreyscale);
    ImGui::Checkbox("Sharpen", &engineSettings.enableSharpen);
    ImGui::Checkbox("Inverse", &engineSettings.enableInverse);
    ImGui::Checkbox("Gamma", &engineSettings.enableGammaCorrection);

    const float step = 0.1f;
    if (ImGui::SliderFloat("GammaOffset", &engineSettings.gammaOffset, -1.0f, 1.0f, "%.2f"))
        engineSettings.gammaOffset = std::round(engineSettings.gammaOffset / step) * step;

}

void ImguiMenu::drawAA(UIContext& ctx)
{
    if (!ImGui::CollapsingHeader("Anti-Aliasing", ImGuiTreeNodeFlags_DefaultOpen)) return;

    ImGui::Checkbox("MSAA", &engineSettings.msaaEnabled);
}


void ImguiMenu::drawWorldSettings(UIContext& ctx)
{
    if (!ImGui::CollapsingHeader("World", ImGuiTreeNodeFlags_DefaultOpen)) return;

    if (ImGui::ColorEdit3("Outline Color", glm::value_ptr(engineSettings.outlineColor)))
        ctx.reg.getMutableWorld(ctx.worldEntity).setOutlineColor(engineSettings.outlineColor);
}

void ImguiMenu::drawBlockPalette(UIContext& ctx)
{
    if (!ImGui::CollapsingHeader("Block Palette", ImGuiTreeNodeFlags_DefaultOpen)) return;

    int currentBlock = ctx.player.getBlockToPlace();

    for (const auto& entry : blockPalette) {
        ImGui::PushID(entry.entity);

        if (entry.diffuseTexture != 0) {
            ImGui::Image((ImTextureID)(intptr_t)entry.diffuseTexture, ImVec2(32, 32));
            ImGui::SameLine();
        }

        if (ImGui::Selectable(entry.name.c_str(), entry.entity == currentBlock))
            ctx.player.changeSelectedBlock(entry.entity);

        ImGui::PopID();
    }
}

void ImguiMenu::drawCullingDebug()
{
    if (!ImGui::CollapsingHeader("Face Culling Debug", ImGuiTreeNodeFlags_DefaultOpen)) return;

    ImGui::Checkbox("Cull Face", &debugSettings.cullFace);
    ImGui::Checkbox("Wireframe", &debugSettings.wireframe);
    ImGui::Checkbox("Show Front/Back Colors", &debugSettings.showFaceColors);

    ImGui::Separator();
    GLint cullMode, frontFace;
    glGetIntegerv(GL_CULL_FACE_MODE, &cullMode);
    glGetIntegerv(GL_FRONT_FACE, &frontFace);
    ImGui::Text("GL_CULL_FACE: %s", glIsEnabled(GL_CULL_FACE) ? "ON" : "OFF");
    ImGui::Text("Cull mode: %s", cullMode == GL_BACK ? "BACK" : cullMode == GL_FRONT ? "FRONT" : "FRONT_AND_BACK");
    ImGui::Text("Front face: %s", frontFace == GL_CCW ? "CCW" : "CW");
}

void ImguiMenu::drawFrameInfo(UIContext& ctx) 
{
    ImGui::Text("FPS: %d", static_cast<int>(ctx.averageFps));
    ImGui::Text("Frame Time: %.3f ms", ctx.averageMs);
}
