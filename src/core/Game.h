// =============================================================================
// Game.h - Owns everything: the window, timing (deltaTime), input, the shader,
// all models, both scenes, the player and the camera. Runs the main loop.
//
// Teammates can reach any of it from anywhere with:
//     Game& game = *Game::get();
//     game.player().getPosition();
//     game.activeScene().find("hospital_bed");
//
// Look for these comments in Game.cpp - they mark where your code plugs in:
//     // Camera member: hook here
//     // Interaction member: hook here
//     // Lighting/Horror member: hook here
// =============================================================================
#pragma once

#include "audio/SoundEffects.h"
#include "camera/Camera.h"
#include "camera/CameraUI.h"
#include "core/Input.h"
#include "graphics/ModelLibrary.h"
#include "graphics/Shader.h"
#include "player/Player.h"
#include "world/Interactions.h"
#include "world/Objectives.h"
#include "world/Scene.h"

#include <memory>
#include <string>
#include <vector>

struct GLFWwindow;

class Game {
public:
    Game(int argc, char** argv);
    ~Game();

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    // Creates the window + OpenGL context and loads everything.
    // Returns false (after printing why) if something essential failed.
    bool init();

    // Runs until the window is closed (or Escape is pressed).
    void run();

    // The one running Game (nullptr before construction / after destruction).
    static Game* get() { return s_instance; }

    // ---- Access for teammates ----------------------------------------------
    GLFWwindow* window() const { return m_window; }
    float deltaTime() const { return m_deltaTime; }   // seconds since last frame
    double time() const { return m_time; }            // seconds since start
    const Input& input() const { return m_input; }
    Player& player() { return m_player; }
    Camera& camera() { return m_camera; }
    Shader& shader() { return *m_shader; }
    ModelLibrary& models() { return m_models; }

    Scene& activeScene() { return *m_scenes[m_activeSceneIndex]; }
    int activeSceneIndex() const { return m_activeSceneIndex; }
    int sceneCount() const { return static_cast<int>(m_scenes.size()); }
    Scene& sceneAt(int index) { return *m_scenes[index]; }

    // Switch to scene `index` (0 = Ward, 1 = Operating Room). Safe to call
    // at any time; an invalid index is ignored.
    void switchScene(int index);

    // Shared toggle for camera shake, light flicker, and ambient prop motion.
    bool isHorrorActive() const { return m_horrorActive; }
    void setHorrorActive(bool active);

    int framebufferWidth() const { return m_fbWidth; }
    int framebufferHeight() const { return m_fbHeight; }

private:
    void processInput();
    void update();
    void render();
    void shutdown();

    void updateWindowTitle();
    void applyFrameCap(double frameStartTime);
    void cycleFrameCap();
    void startSpeedTest();
    void updateSpeedTest();
    void printHelp() const;

    static void framebufferSizeCallback(GLFWwindow* window, int width, int height);
    static void glfwErrorCallback(int code, const char* description);

    static Game* s_instance;

    // ---- Window & timing ---------------------------------------------------
    GLFWwindow* m_window = nullptr;
    int m_fbWidth = 1280;
    int m_fbHeight = 720;
    float m_deltaTime = 0.0f;
    double m_time = 0.0;
    double m_lastFrameTime = 0.0;
    int m_fpsCap = 0;            // 0 = VSync, -1 = unlimited, >0 = cap
    int m_initialFpsCap = 0;     // from --fps on the command line
    double m_titleTimer = 0.0;
    int m_framesSinceTitle = 0;
    float m_shownFps = 0.0f;

    // ---- Systems ---------------------------------------------------------------
    Input m_input;
    std::unique_ptr<Shader> m_shader;
    ModelLibrary m_models;
    std::vector<std::unique_ptr<Scene>> m_scenes;
    int m_activeSceneIndex = 0;
    Player m_player;
    PlayerInput m_playerInput;
    Interactions m_interactions;
    SoundEffects m_soundEffects;
    Objectives m_objectives;   // the game's aim: inspect every interactive object
    Camera m_camera;
    CameraUI m_cameraUI;   // on-screen Top / Front / Side / Perspective buttons

    // ---- Debug: frame-rate independence test (F5) ------------------------------
    struct SpeedTest {
        bool active = false;
        glm::vec3 startPos{ 0.0f };
        double elapsed = 0.0;
        int frames = 0;
        bool touchedWall = false;
    } m_speedTest;

    bool m_horrorActive = false;
    bool m_flashlightHigh = true;
    float m_lampLevel = 1.0f;   // ceiling lamp brightness, [ / ] keys (0 = off, 2 = double)
    int m_lampColor = 0;        // ceiling lamp color preset, N key
    bool m_initialized = false;
};
