// =============================================================================
// CameraUI.cpp - Dear ImGui panel with the Top / Front / Side / Perspective
// buttons. See CameraUI.h.
// =============================================================================
#include "camera/CameraUI.h"

#include "camera/Camera.h"
#include "world/GameObject.h"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>

namespace {
constexpr float BUTTON_WIDTH = 140.0f;
constexpr float BUTTON_HEIGHT = 38.0f;
constexpr float FONT_SIZE = 18.0f;
const char* const NICE_FONT = "C:/Windows/Fonts/segoeui.ttf"; // used only if it exists

// Colors for the highlighted (active) button.
const ImVec4 ACTIVE_COLOR(0.70f, 0.12f, 0.12f, 1.0f);
const ImVec4 ACTIVE_HOVER_COLOR(0.82f, 0.18f, 0.18f, 1.0f);

// One big button; drawn highlighted when `active`. Returns true when clicked.
bool viewButton(const char* label, bool active)
{
    if (active) {
        ImGui::PushStyleColor(ImGuiCol_Button, ACTIVE_COLOR);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ACTIVE_HOVER_COLOR);
    }
    const bool clicked = ImGui::Button(label, ImVec2(BUTTON_WIDTH, BUTTON_HEIGHT));
    if (active) {
        ImGui::PopStyleColor(2);
    }
    return clicked;
}

bool fileExists(const char* path)
{
    std::ifstream file(path);
    return file.good();
}
// Anchor the prompt to the same object that the E key can select.
void drawInteractionPrompt(const Camera& camera, const GameObject& target)
{
    const glm::vec4 clip = camera.getProjection() * camera.getView() *
                           glm::vec4(target.focusCamTarget, 1.0f);
    if (clip.w <= 0.0f) {
        return;
    }
    const glm::vec3 ndc = glm::vec3(clip) / clip.w;
    if (std::abs(ndc.z) > 1.0f) {
        return;
    }

    const ImVec2 display = ImGui::GetIO().DisplaySize;
    constexpr float padding = 8.0f;
    constexpr float keySize = 28.0f;
    constexpr float gap = 9.0f;
    const ImVec2 key = ImGui::CalcTextSize("E");
    const std::string text = "Inspect " + target.label();
    const ImVec2 label = ImGui::CalcTextSize(text.c_str());
    const float width = padding * 2.0f + keySize + gap + label.x;
    const float height = keySize + padding * 2.0f;
    if (display.x < width + padding * 2.0f || display.y < height + padding * 2.0f) {
        return;
    }

    const float x = std::clamp((ndc.x + 1.0f) * display.x * 0.5f + 18.0f,
                               padding, display.x - width - padding);
    const float y = std::clamp((1.0f - ndc.y) * display.y * 0.5f - height - 8.0f,
                               padding, display.y - height - padding);
    auto* draw = ImGui::GetForegroundDrawList();
    draw->AddRectFilled({x, y}, {x + width, y + height}, IM_COL32(12, 18, 21, 202), 5.0f);
    const ImVec2 keyMin(x + padding, y + padding);
    const ImVec2 keyMax(keyMin.x + keySize, keyMin.y + keySize);
    draw->AddRectFilled(keyMin, keyMax, IM_COL32(27, 63, 68, 230), 3.0f);
    draw->AddRect(keyMin, keyMax, IM_COL32(112, 184, 187, 240), 3.0f);
    draw->AddText({keyMin.x + (keySize - key.x) * 0.5f, y + (height - key.y) * 0.5f},
                  IM_COL32_WHITE, "E");
    draw->AddText({keyMax.x + gap, y + (height - label.y) * 0.5f},
                  IM_COL32_WHITE, text.c_str());
}

} // namespace

bool CameraUI::init(GLFWwindow* window)
{
    if (m_ready) {
        return true;
    }
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr; // don't write imgui.ini next to the game

    // A readable font for the video; ImGui's built-in font otherwise.
    if (fileExists(NICE_FONT)) {
        io.Fonts->AddFontFromFileTTF(NICE_FONT, FONT_SIZE);
    }

    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 6.0f;
    style.FrameRounding = 4.0f;

    // true = ImGui installs its own GLFW mouse/keyboard callbacks (and chains
    // to any existing ones). Game's Input class polls keys, so nothing clashes.
    if (!ImGui_ImplGlfw_InitForOpenGL(window, true) ||
        !ImGui_ImplOpenGL3_Init("#version 330 core")) {
        std::cerr << "[CameraUI] WARNING: ImGui failed to start - camera buttons hidden "
                     "(the T / F / G / V keys still work).\n";
        ImGui::DestroyContext();
        return false;
    }
    m_ready = true;
    return true;
}

void CameraUI::shutdown()
{
    if (!m_ready) {
        return;
    }
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    m_ready = false;
}

void CameraUI::draw(Camera& camera, const GameObject* interactionTarget,
                    const std::string& goalLine, bool goalComplete,
                    const std::string& lightsLine)
{
    if (!m_ready) {
        return;
    }
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    // Small fixed panel in the top-left corner.
    ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.6f);
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                   ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize |
                                   ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse |
                                   ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav;
    ImGui::Begin("Camera", nullptr, flags);

    // The game's aim (inspect every object): yellow while playing, green when done.
    if (!goalLine.empty()) {
        ImGui::TextColored(goalComplete ? ImVec4(0.45f, 1.0f, 0.5f, 1.0f)
                                        : ImVec4(1.0f, 0.85f, 0.35f, 1.0f),
                           "%s", goalLine.c_str());
    }

    ImGui::Text("Camera: %s", camera.getModeName());

    const CameraMode before = camera.getMode();

    // Four separate buttons; each does the same as its key. In Top view the
    // room fills the middle of the screen, so the buttons go 2 x 2 to keep the
    // panel inside the empty margin left of the room instead of covering it.
    const bool compact = (before == CameraMode::Top);
    if (viewButton("Top (T)", before == CameraMode::Top)) {
        camera.setMode(CameraMode::Top);
    }
    ImGui::SameLine();
    if (viewButton("Front (F)", before == CameraMode::Front)) {
        camera.setMode(CameraMode::Front);
    }
    if (!compact) ImGui::SameLine();
    if (viewButton("Side (G)", before == CameraMode::Side)) {
        camera.setMode(CameraMode::Side);
    }
    ImGui::SameLine();
    if (viewButton("Perspective (V)", !Camera::isOverviewMode(before))) {
        camera.perspectiveButton();
    }

    // One-line hint so the player always knows how to get back.
    if (camera.isFocusing()) {
        ImGui::TextDisabled(camera.isReturning() ? "Focus: returning..." : "Focus: looking at object");
    } else {
        ImGui::TextDisabled(Camera::isOverviewMode(before)
                                ? "Perspective (V): back to walking view"
                                : "Perspective (V): first <-> third person");
    }

    // Shake indicator (horror mode / jump scares).
    if (camera.getShakeStrength() > 0.01f) {
        ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "Camera shake: %s",
                           camera.isHorrorMode() ? "horror" : "settling");
    }

    // Light controls (L, [ / ], N) and their current state.
    if (!lightsLine.empty()) {
        ImGui::TextDisabled("%s", lightsLine.c_str());
    }

    ImGui::End();

    // Crosshair in first person: shows exactly where the nurse is facing.
    // Green = an object can be used with E right now.
    if (before == CameraMode::FirstPerson && !camera.isFocusing()) {
        const ImVec2 size = ImGui::GetIO().DisplaySize;
        const ImVec2 center(size.x * 0.5f, size.y * 0.5f);
        const ImU32 color = interactionTarget ? IM_COL32(90, 255, 120, 230)
                                              : IM_COL32(255, 255, 255, 150);
        auto* draw = ImGui::GetForegroundDrawList();
        draw->AddCircleFilled(center, 3.0f, color);
        draw->AddCircle(center, 6.0f, IM_COL32(0, 0, 0, 120), 0, 1.5f);
    }

    if (camera.getMode() != before) {
        std::cout << "[Camera] " << camera.getModeName() << " (button)\n";
    }

    if (interactionTarget) drawInteractionPrompt(camera, *interactionTarget);

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
