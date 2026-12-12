// =============================================================================
// CameraUI.h - The on-screen camera panel (Dear ImGui), Part B.
//
// Shows four separate buttons, each also bound to a key:
//     [ Top (T) ]  [ Front (F) ]  [ Side (G) ]  [ Perspective (V) ]
// plus the name of the current camera mode. The button of the active view is
// highlighted. Clicking a button does exactly what its key does.
//
// Game uses it like this:
//     init(window)   - once, after the OpenGL context exists (Game::init)
//     draw(camera, target) - every frame, as the LAST thing in Game::render
//     shutdown()     - before the window is destroyed (Game::shutdown)
// =============================================================================
#pragma once

#include <string>

class Camera;
class GameObject;
struct GLFWwindow;

class CameraUI {
public:
    // Sets up ImGui for this window. Returns false if it failed (the game
    // still runs; the camera keys keep working without the buttons).
    bool init(GLFWwindow* window);

    // Frees ImGui. Safe to call more than once or after a failed init.
    void shutdown();

    // Draws the panel on top of the 3D scene and applies button clicks.
    // goalLine / goalComplete: the "inspect every object" progress line
    // (see world/Objectives.h); empty = not shown.
    // lightsLine: current flashlight / ceiling lamp state; empty = not shown.
    // Also draws a crosshair in first person (green when E can be used).
    void draw(Camera& camera, const GameObject* interactionTarget,
              const std::string& goalLine = "", bool goalComplete = false,
              const std::string& lightsLine = "");

    bool isReady() const { return m_ready; }

private:
    bool m_ready = false;
};
