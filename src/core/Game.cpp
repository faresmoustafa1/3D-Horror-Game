// =============================================================================
// Game.cpp - Window creation, the main loop (input -> update -> render),
// scene switching and the debug tools used by the test checklist.
//
// Main loop, once per frame:
//   1. deltaTime = time since the previous frame
//   2. processInput()  - read keyboard (edge detection for 1/2/F-keys)
//   3. update()        - move player, clamp to bounds, update objects, camera
//   4. render()        - clear, set matrices, draw scene + player
//   5. swap buffers, optional frame cap (F2) for testing
// =============================================================================
#include <glad/glad.h> // must come before GLFW
#include <GLFW/glfw3.h>

#include "core/Game.h"

#include "core/Paths.h"
#include "graphics/Texture.h"
#include "world/AssetPaths.h"
#include "world/SceneFactory.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <thread>

namespace {
constexpr int WINDOW_WIDTH = 1280;
constexpr int WINDOW_HEIGHT = 720;
constexpr const char* WINDOW_TITLE = "Abandoned Hospital";

// A frame longer than this (window dragged, breakpoint hit...) is treated as
// this long, so the player can't teleport through a wall after a freeze.
constexpr float MAX_DELTA_TIME = 0.1f;

SoundCue interactionCue(const GameObject& object)
{
    if (object.name == "wheelchair") return SoundCue::Wheelchair;
    if (object.name == "visitor_chair") return SoundCue::SeatCreak;
    if (object.interaction == Interaction::Color) return SoundCue::Monitor;
    return SoundCue::Metal;
}

// ---- Lighting -----------------------------------------------------------------
// Ambient (light that reaches everything). Kept low so the three real lights
// (moon, ceiling lamp, flashlight) stand out clearly on the textured models.
constexpr float AMBIENT_NORMAL = 0.30f;
constexpr float AMBIENT_HORROR = 0.22f;

// Ceiling lamp color presets, cycled with N (multiplied with the lamp's own color).
const glm::vec3 LAMP_COLORS[] = {
    { 1.00f, 1.00f, 1.00f },   // warm (the lamp's own color)
    { 0.75f, 0.92f, 1.20f },   // cold white
    { 0.60f, 1.15f, 0.55f },   // sickly green
    { 0.45f, 0.55f, 1.25f },   // dim blue
};
const char* const LAMP_COLOR_NAMES[] = { "warm", "cold white", "sickly green", "dim blue" };
constexpr int LAMP_COLOR_COUNT = 4;
constexpr float LAMP_LEVEL_STEP = 0.25f;
constexpr float LAMP_LEVEL_MAX = 2.0f;

// Automatic light effect outside horror mode: the old ceiling tube is steady,
// but every 6.3 s it stutters (blinks) for about half a second. Time-based.
float lampStutter(float time)
{
    const float t = std::fmod(time, 6.3f);
    if (t > 0.45f) {
        return 1.0f;
    }
    return std::sin(t * 70.0f) > 0.0f ? 1.0f : 0.45f;
}

} // namespace

Game* Game::s_instance = nullptr;

// -----------------------------------------------------------------------------
// Construction / destruction
// -----------------------------------------------------------------------------
Game::Game(int argc, char** argv)
{
    s_instance = this;
    // Optional: --fps <n> starts with a frame cap (0 = vsync, -1 = unlimited).
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == "--fps") {
            m_initialFpsCap = std::atoi(argv[i + 1]);
        }
    }
}

Game::~Game()
{
    shutdown();
    if (s_instance == this) {
        s_instance = nullptr;
    }
}

void Game::glfwErrorCallback(int code, const char* description)
{
    std::cerr << "[GLFW] Error " << code << ": " << description << "\n";
}

// -----------------------------------------------------------------------------
// init: window, OpenGL, shader, scenes, player
// -----------------------------------------------------------------------------
bool Game::init()
{
    glfwSetErrorCallback(glfwErrorCallback);
    if (!glfwInit()) {
        std::cerr << "[Game] Failed to initialize GLFW\n";
        return false;
    }

    // OpenGL 3.3 CORE profile (no fixed-function / legacy calls allowed).
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE); // required on macOS
    glfwWindowHint(GLFW_SAMPLES, 4);                        // 4x MSAA

    m_window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, WINDOW_TITLE, nullptr, nullptr);
    if (!m_window) {
        std::cerr << "[Game] Failed to create a window with OpenGL 3.3 core. "
                     "Update your graphics driver.\n";
        return false;
    }
    glfwMakeContextCurrent(m_window);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::cerr << "[Game] Failed to load OpenGL functions with GLAD\n";
        return false;
    }

    GLint major = 0, minor = 0;
    glGetIntegerv(GL_MAJOR_VERSION, &major);
    glGetIntegerv(GL_MINOR_VERSION, &minor);
    std::cout << "[Game] OpenGL " << major << "." << minor << " core | "
              << glGetString(GL_RENDERER) << "\n";

    // Resize handling: the callback finds this Game through the user pointer.
    glfwSetWindowUserPointer(m_window, this);
    glfwSetFramebufferSizeCallback(m_window, framebufferSizeCallback);
    glfwGetFramebufferSize(m_window, &m_fbWidth, &m_fbHeight);
    glViewport(0, 0, m_fbWidth, m_fbHeight);
    m_camera.setViewportSize(m_fbWidth, m_fbHeight);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    // Face culling stays OFF: many downloaded models have mixed winding.

    // ---- Shader ------------------------------------------------------------
    m_shader = std::make_unique<Shader>(Paths::shader("basic.vert"), Paths::shader("basic.frag"));
    if (!m_shader->isValid()) {
        std::cerr << "[Game] The basic shader failed to load. Is the project root correct?\n"
                     "       Run with --root <folder containing shaders/ and assets/>\n";
        return false;
    }

    // ---- Scenes + player -------------------------------------------------------
    m_scenes = SceneFactory::buildAll(m_models);
    m_player.setModel(m_models.get(AssetPaths::NURSE, AssetPaths::NURSE_TEX));

    m_activeSceneIndex = 0;
    m_player.placeAt(activeScene().playerStart, activeScene().playerStartYaw);
    m_camera.followFirstPerson(m_player);

    std::cout << "[Game] Ready: " << m_models.size() << " models, "
              << TextureCache::size() << " textures, " << m_scenes.size() << " scenes.\n";

    // Camera member: on-screen camera buttons (Dear ImGui). If this fails the
    // game still runs and the T / F / G / V keys still work.
    m_cameraUI.init(m_window);
    m_soundEffects.init();
    // Game aim: count every interactive object in both rooms.
    for (int i = 0; i < sceneCount(); ++i) {
        m_objectives.addScene(sceneAt(i), i);
    }

    m_fpsCap = m_initialFpsCap;
    glfwSwapInterval(m_fpsCap == 0 ? 1 : 0);

    printHelp();
    m_lastFrameTime = glfwGetTime();
    m_initialized = true;
    return true;
}

// -----------------------------------------------------------------------------
// Main loop
// -----------------------------------------------------------------------------
void Game::run()
{
    if (!m_initialized) {
        return;
    }
    while (!glfwWindowShouldClose(m_window)) {
        const double frameStart = glfwGetTime();

        // 1. Time-based movement: everything is multiplied by this.
        m_deltaTime = static_cast<float>(frameStart - m_lastFrameTime);
        m_lastFrameTime = frameStart;
        if (m_deltaTime > MAX_DELTA_TIME) {
            m_deltaTime = MAX_DELTA_TIME;
        }
        m_time = frameStart;

        // 2-4.
        glfwPollEvents();
        processInput();
        update();
        render();

        // 5.
        glfwSwapBuffers(m_window);
        updateWindowTitle();
        applyFrameCap(frameStart);
    }
}

// -----------------------------------------------------------------------------
// Input
// -----------------------------------------------------------------------------
void Game::processInput()
{
    m_input.update(m_window);

    if (m_input.wasPressed(GLFW_KEY_ESCAPE)) {
        glfwSetWindowShouldClose(m_window, GLFW_TRUE);
    }

    // ---- Scene switching (edge detection: once per key press) -------------
    if (m_input.wasPressed(GLFW_KEY_1) || m_input.wasPressed(GLFW_KEY_KP_1)) {
        switchScene(0);
    }
    if (m_input.wasPressed(GLFW_KEY_2) || m_input.wasPressed(GLFW_KEY_KP_2)) {
        switchScene(1);
    }

    // ---- Debug keys -------------------------------------------------------------
    if (m_input.wasPressed(GLFW_KEY_F1)) printHelp();
    if (m_input.wasPressed(GLFW_KEY_F2)) cycleFrameCap();
    if (m_input.wasPressed(GLFW_KEY_F5) && !m_camera.isFocusing()) startSpeedTest();
    if (m_input.wasPressed(GLFW_KEY_B)) {
        m_player.body().visible = !m_player.body().visible;
        std::cout << "[Game] Nurse body " << (m_player.body().visible ? "shown" : "hidden") << "\n";
    }

    // ---- Player movement intent (held keys) -------------------------------------
    PlayerInput in;
    if (m_input.isDown(GLFW_KEY_W)) in.moveForward += 1.0f;
    if (m_input.isDown(GLFW_KEY_S)) in.moveForward -= 1.0f;
    if (m_input.isDown(GLFW_KEY_D)) in.moveRight += 1.0f;
    if (m_input.isDown(GLFW_KEY_A)) in.moveRight -= 1.0f;
    if (m_input.isDown(GLFW_KEY_RIGHT)) in.turn += 1.0f;
    if (m_input.isDown(GLFW_KEY_LEFT)) in.turn -= 1.0f;
    if (m_input.isDown(GLFW_KEY_UP)) in.look += 1.0f;
    if (m_input.isDown(GLFW_KEY_DOWN)) in.look -= 1.0f;
    m_playerInput = in;

    // Camera member: T / F / G = top / front / side view,
    //                V = perspective (first <-> third person, or back from a view).
    const CameraMode cameraBefore = m_camera.getMode();
    if (m_input.wasPressed(GLFW_KEY_T)) m_camera.setMode(CameraMode::Top);
    if (m_input.wasPressed(GLFW_KEY_F)) m_camera.setMode(CameraMode::Front);
    if (m_input.wasPressed(GLFW_KEY_G)) m_camera.setMode(CameraMode::Side);
    if (m_input.wasPressed(GLFW_KEY_V)) m_camera.perspectiveButton();
    if (m_camera.getMode() != cameraBefore) {
        std::cout << "[Camera] " << m_camera.getModeName() << "\n";
    }

    if (m_input.wasPressed(GLFW_KEY_L)) {
        m_flashlightHigh = !m_flashlightHigh;
        m_soundEffects.play(SoundCue::Flashlight);
        std::cout << "[Flashlight] " << (m_flashlightHigh ? "HIGH" : "LOW") << '\n';
    }

    // Ceiling lamp: [ / ] dim / brighten, N = next color.
    if (m_input.wasPressed(GLFW_KEY_LEFT_BRACKET) || m_input.wasPressed(GLFW_KEY_RIGHT_BRACKET)) {
        const float step = m_input.wasPressed(GLFW_KEY_RIGHT_BRACKET) ? LAMP_LEVEL_STEP : -LAMP_LEVEL_STEP;
        m_lampLevel = glm::clamp(m_lampLevel + step, 0.0f, LAMP_LEVEL_MAX);
        std::cout << "[Ceiling lamp] brightness " << static_cast<int>(m_lampLevel * 100.0f + 0.5f) << "%\n";
    }
    if (m_input.wasPressed(GLFW_KEY_N)) {
        m_lampColor = (m_lampColor + 1) % LAMP_COLOR_COUNT;
        std::cout << "[Ceiling lamp] color " << LAMP_COLOR_NAMES[m_lampColor] << '\n';
    }

    if (m_input.wasPressed(GLFW_KEY_H)) {
        setHorrorActive(!isHorrorActive());
        std::cout << "[Horror] " << (isHorrorActive() ? "ON" : "OFF") << '\n';
    }

    // Camera member: the player stands still while the camera is focused on an object.
    if (m_camera.isFocusing()) {
        m_playerInput = PlayerInput{};
    }
}

void Game::setHorrorActive(bool active)
{
    if (m_horrorActive == active) return;

    m_horrorActive = active;
    if (active) {
        m_soundEffects.play(SoundCue::Horror);    // short sting
        m_soundEffects.startHorrorMusic();        // + looping horror music (fades in)
    } else {
        m_soundEffects.stop(SoundCue::Horror);
        m_soundEffects.stopHorrorMusic();         // fades out
    }
}

// -----------------------------------------------------------------------------
// Update
// -----------------------------------------------------------------------------
void Game::update()
{
    const float dt = m_deltaTime;
    Scene& scene = activeScene();

    // During the F5 speed test the game "holds W" for you.
    if (m_speedTest.active) {
        m_playerInput = PlayerInput{};
        m_playerInput.moveForward = 1.0f;
    }

    // Move/turn the player, then clamp to this scene's boundaries.
    m_player.update(m_playerInput, dt, scene.bounds);
    // Furniture blocks the player too (props above head height don't).
    {
        const glm::vec3 feet = m_player.getPosition();
        glm::vec3 pushed = scene.pushOutOfProps(feet, Player::BODY_RADIUS, Player::BODY_HEIGHT);
        if (pushed != feet) {
            bool clamped = false;
            pushed = scene.bounds.clamp(pushed, Player::BODY_RADIUS, clamped);
            m_player.pushTo(pushed, true);
        }
    }
    updateSpeedTest();
    const Player::Footstep footstep = m_player.footstepThisFrame();
    if (footstep != Player::Footstep::None) {
        m_soundEffects.play(footstep == Player::Footstep::Left ? SoundCue::StepLeft : SoundCue::StepRight);
    }
    if (m_player.justHitBoundary()) m_soundEffects.play(SoundCue::Boundary);

    // Animated objects (teammates' GameObject subclasses).
    scene.update(dt);

    const GameObject* animated = m_interactions.update(scene, m_player, m_camera,
                                                       m_input.wasPressed(GLFW_KEY_E), m_horrorActive, dt);
    if (m_interactions.active()) m_speedTest.active = false;
    m_objectives.update(m_activeSceneIndex, m_interactions);

    // Camera member: place the camera for the current mode
    // (first/third person or top/front/side view). While the horror flag is
    // on, the camera shakes (Lighting/Horror member only toggles the flag).
    m_camera.setHorrorMode(m_horrorActive);
    m_camera.update(m_player, scene, dt);
    m_soundEffects.setListener(m_camera.getPosition(), m_camera.getFront());
    if (animated) m_soundEffects.playAt(interactionCue(*animated), animated->focusCamTarget);
}

// -----------------------------------------------------------------------------
// Render
// -----------------------------------------------------------------------------
void Game::render()
{
    const Scene& scene = activeScene();
    glClearColor(scene.clearColor.r, scene.clearColor.g, scene.clearColor.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (m_fbWidth == 0 || m_fbHeight == 0) {
        return; // minimized
    }

    m_shader->use();
    m_shader->setMat4("uView", m_camera.getView());
    m_shader->setMat4("uProjection", m_camera.getProjection());

    const float time = static_cast<float>(m_time);
    m_shader->setVec3("uViewPos", m_camera.getPosition());
    m_shader->setVec3("uWindowCenter", scene.moonWindowCenter);
    m_shader->setVec3("uWindowHalfSize", glm::vec3(scene.moonWindowHalfSize, 0.0f));
    m_shader->setFloat("uAmbient", m_horrorActive ? AMBIENT_HORROR : AMBIENT_NORMAL);
    const int lightCount = static_cast<int>(glm::min(scene.lights.size(), size_t{8}));
    m_shader->setInt("uLightCount", lightCount);
    for (int i = 0; i < lightCount; ++i) {
        const auto& light = scene.lights[i];
        const std::string uniform = "uLights[" + std::to_string(i) + "].";
        const bool point = light.type == LightPlaceholder::Type::Point;
        const bool spot = light.type == LightPlaceholder::Type::Spot;
        // Horror: point + spot flicker hard. Normal: the ceiling lamp stutters now and then.
        float flicker = 1.0f;
        if (m_horrorActive && (point || spot)) {
            flicker = 0.52f + 0.28f * std::sin(8.0f * time + i) + 0.18f * std::sin(23.0f * time);
        } else if (point) {
            flicker = lampStutter(time);
        }
        const glm::vec3 position = spot
            ? m_player.getEyePosition() + 0.13f * m_player.getRight() - glm::vec3(0, 0.14f, 0)
            : light.position;
        glm::vec3 direction = spot ? m_player.getFront() : light.direction;
        if (m_horrorActive && spot) {
            direction = glm::normalize(direction + m_player.getRight() * (0.075f * std::sin(2.6f * time))
                                                  + glm::vec3(0, 0.04f * std::sin(3.2f * time), 0));
        }
        // Ceiling lamp color preset (N), then horror turns it red.
        glm::vec3 color = point ? light.color * LAMP_COLORS[m_lampColor] : light.color;
        if (m_horrorActive && point) {
            color *= glm::vec3(1.0f, 0.20f, 0.16f);
        }
        float level = 1.0f;
        if (spot && !m_flashlightHigh) level = 0.28f;   // L key
        if (point) level = m_lampLevel;                  // [ / ] keys
        const float intensity = light.enabled ? light.intensity * flicker * level : 0.0f;
        if (point && scene.ceilingFixture) {
            scene.ceilingFixture->emission = color * intensity * 0.65f;
        }

        m_shader->setInt(uniform + "type", static_cast<int>(light.type));
        m_shader->setVec3(uniform + "position", position);
        m_shader->setVec3(uniform + "direction", direction);
        m_shader->setVec3(uniform + "color", color);
        m_shader->setFloat(uniform + "intensity", intensity);
        m_shader->setFloat(uniform + "inner", std::cos(glm::radians(light.innerCutoffDeg)));
        m_shader->setFloat(uniform + "outer", std::cos(glm::radians(light.outerCutoffDeg)));
    }

    scene.draw(*m_shader);
    m_player.draw(*m_shader);

    // Camera member: camera buttons, drawn LAST so they are on top of everything.
    const std::string lightsLine =
        std::string("Lights: flashlight ") + (m_flashlightHigh ? "high" : "low") + " (L)  |  lamp " +
        std::to_string(static_cast<int>(m_lampLevel * 100.0f + 0.5f)) + "% " +
        LAMP_COLOR_NAMES[m_lampColor] + " ([ ] N)";
    m_cameraUI.draw(m_camera, m_interactions.available(),
                    m_objectives.statusLine(), m_objectives.isComplete(), lightsLine);
}

// -----------------------------------------------------------------------------
// Scene switching
// -----------------------------------------------------------------------------
void Game::switchScene(int index)
{
    if (index < 0 || index >= sceneCount()) {
        std::cerr << "[Game] No scene with index " << index << "\n";
        return;
    }
    if (index == m_activeSceneIndex) {
        std::cout << "[Game] Already in " << activeScene().name << "\n";
        return;
    }

    m_interactions.reset(activeScene());
    m_soundEffects.stopInteractions();
    m_activeSceneIndex = index;
    Scene& scene = activeScene();
    m_player.placeAt(scene.playerStart, scene.playerStartYaw);
    m_speedTest.active = false;

    // Everything is already loaded, so switching is instant and safe to spam.
    std::cout << "[Game] Switched to scene " << (index + 1) << ": " << scene.name << "\n";

    // Camera member: the player teleported, so don't glide across the room,
    // and drop any focus on an object of the old scene.
    m_camera.snapNextFrame();
    m_camera.cancelFocus();
    // Lighting/Horror member: hook here (switch light set, ambience sound).
}

// -----------------------------------------------------------------------------
// Window resize
// -----------------------------------------------------------------------------
void Game::framebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    Game* game = static_cast<Game*>(glfwGetWindowUserPointer(window));
    if (!game) {
        return;
    }
    game->m_fbWidth = width;
    game->m_fbHeight = height;
    glViewport(0, 0, width, height);
    game->m_camera.setViewportSize(width, height); // ignores 0 (minimized)
}

// -----------------------------------------------------------------------------
// Debug helpers (window title, FPS cap, speed test)
// -----------------------------------------------------------------------------
void Game::updateWindowTitle()
{
    m_framesSinceTitle++;
    const double now = glfwGetTime();
    if (now - m_titleTimer < 0.25) {
        return;
    }
    m_shownFps = static_cast<float>(m_framesSinceTitle / (now - m_titleTimer));
    m_titleTimer = now;
    m_framesSinceTitle = 0;

    char cap[32];
    if (m_fpsCap == 0) std::snprintf(cap, sizeof(cap), "VSync");
    else if (m_fpsCap < 0) std::snprintf(cap, sizeof(cap), "unlimited");
    else std::snprintf(cap, sizeof(cap), "cap %d", m_fpsCap);

    std::string status;
    if (const GameObject* object = m_interactions.active()) {
        status += " | Inspecting " + object->label();
    } else if (const GameObject* object = m_interactions.available()) {
        status += " | E: " + object->label();
    }
    if (m_horrorActive) status += " | Horror";
    // (Flashlight / lamp state is shown in the on-screen panel instead, so the
    //  title stays short enough for Windows to show it completely.)

    const glm::vec3 p = m_player.getPosition();
    char title[512];
    std::snprintf(title, sizeof(title),
                  "%s | [%d] %s%s | %s | %.0f FPS (%s) | pos x=%.2f z=%.2f | yaw %.0f pitch %.0f%s",
                  WINDOW_TITLE, m_activeSceneIndex + 1, activeScene().name.c_str(), status.c_str(),
                  m_camera.getModeName(),
                  m_shownFps, cap, p.x, p.z, m_player.getYaw(), m_player.getPitch(),
                  m_player.hitBoundaryThisFrame() ? " | BOUNDARY" : "");
    glfwSetWindowTitle(m_window, title);
}

void Game::applyFrameCap(double frameStartTime)
{
    if (m_fpsCap <= 0) {
        return; // VSync or unlimited
    }
    // Busy-wait (with yield) until the frame took exactly 1/cap seconds.
    // Sleeping is too imprecise on Windows (~15 ms steps) for 144 FPS.
    const double target = 1.0 / static_cast<double>(m_fpsCap);
    while (glfwGetTime() - frameStartTime < target) {
        std::this_thread::yield();
    }
}

void Game::cycleFrameCap()
{
    // VSync -> 30 -> 60 -> 144 -> unlimited -> VSync ...
    switch (m_fpsCap) {
    case 0:   m_fpsCap = 30;  break;
    case 30:  m_fpsCap = 60;  break;
    case 60:  m_fpsCap = 144; break;
    case 144: m_fpsCap = -1;  break;
    default:  m_fpsCap = 0;   break;
    }
    glfwSwapInterval(m_fpsCap == 0 ? 1 : 0);
    if (m_fpsCap == 0) std::cout << "[Game] Frame cap: VSync\n";
    else if (m_fpsCap < 0) std::cout << "[Game] Frame cap: unlimited\n";
    else std::cout << "[Game] Frame cap: " << m_fpsCap << " FPS\n";
}

void Game::startSpeedTest()
{
    // Walk straight forward from the scene start for 1 second of real time.
    m_player.placeAt(activeScene().playerStart, activeScene().playerStartYaw);
    m_camera.snapNextFrame(); // Camera member: teleport, so no third-person glide
    m_speedTest = SpeedTest{};
    m_speedTest.active = true;
    m_speedTest.startPos = m_player.getPosition();
    std::cout << "[SpeedTest] Walking forward for 1 second...\n";
}

void Game::updateSpeedTest()
{
    if (!m_speedTest.active) {
        return;
    }
    m_speedTest.elapsed += m_deltaTime;
    m_speedTest.frames++;
    if (m_player.hitBoundaryThisFrame()) {
        m_speedTest.touchedWall = true;
    }
    if (m_speedTest.elapsed < 1.0) {
        return;
    }

    const glm::vec3 delta = m_player.getPosition() - m_speedTest.startPos;
    const double distance = std::sqrt(delta.x * delta.x + delta.z * delta.z);
    const double seconds = m_speedTest.elapsed;
    std::printf("[SpeedTest] %d frames in %.3f s (avg %.1f FPS): distance %.3f m, "
                "speed %.3f m/s (expected %.3f m/s)%s\n",
                m_speedTest.frames, seconds, m_speedTest.frames / seconds,
                distance, distance / seconds, static_cast<double>(Player::MOVE_SPEED),
                m_speedTest.touchedWall ? "  [hit a boundary - result invalid]" : "");
    m_speedTest.active = false;
}

void Game::printHelp() const
{
    std::cout <<
        "------------------------------------------------------------\n"
        " Controls\n"
        "   W / S          walk forward / backward\n"
        "   A / D          strafe left / right\n"
        "   Left / Right   turn (yaw)\n"
        "   Up / Down      look up / down (pitch, clamped to +-89)\n"
        "   1 / 2          Ward / Operating Room\n"
        "   V              camera: first person <-> third person (or back from a view)\n"
        "   T / F / G      camera: top / front / side view of the whole room\n"
        "                  (or click the Top / Front / Side / Perspective buttons)\n"
        "   E              interact when close and facing a prop\n"
        "   L              switch the nurse's flashlight between high and low\n"
        "   [ / ]          ceiling lamp dimmer / brighter (0 - 200%)\n"
        "   N              ceiling lamp color: warm / cold white / sickly green / dim blue\n"
        "   H              toggle horror (shake, moving props and lights)\n"
        "   B              show / hide the nurse body (debug)\n"
        "   F1             this help\n"
        "   F2             frame cap: VSync -> 30 -> 60 -> 144 -> unlimited\n"
        "   F5             speed test: walk forward for exactly ~1 s and print distance\n"
        "   Esc            quit\n"
        "------------------------------------------------------------\n";
}

// -----------------------------------------------------------------------------
// Shutdown: GPU objects must be freed BEFORE the OpenGL context is destroyed.
// -----------------------------------------------------------------------------
void Game::shutdown()
{
    if (m_window) {
        glfwMakeContextCurrent(m_window);
        m_cameraUI.shutdown(); // Camera member: free ImGui while the context exists
        m_scenes.clear();
        m_models.clear();
        TextureCache::clear();
        m_shader.reset();
        glfwDestroyWindow(m_window);
        m_window = nullptr;
    }
    glfwTerminate(); // safe to call even if glfwInit failed
    m_initialized = false;
}
