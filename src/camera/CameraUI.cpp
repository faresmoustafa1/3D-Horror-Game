// =============================================================================
// CameraUI.cpp - Dear ImGui panel with the Top / Front / Side / Perspective
// buttons. See CameraUI.h.
// =============================================================================
#include "camera/CameraUI.h"

#include "camera/Camera.h"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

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

void CameraUI::draw(Camera& camera)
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

    ImGui::Text("Camera: %s", camera.getModeName());

    const CameraMode before = camera.getMode();

    // Four separate buttons; each does the same as its key.
    if (viewButton("Top (T)", before == CameraMode::Top)) {
        camera.setMode(CameraMode::Top);
    }
    ImGui::SameLine();
    if (viewButton("Front (F)", before == CameraMode::Front)) {
        camera.setMode(CameraMode::Front);
    }
    ImGui::SameLine();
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
                           camera.isHorrorMode() ? "horror" : "jolt");
    }

    ImGui::End();

    if (camera.getMode() != before) {
        std::cout << "[Camera] " << camera.getModeName() << " (button)\n";
    }

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
