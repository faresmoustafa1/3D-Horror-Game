// =============================================================================
// Camera.h - Part B camera system.
//
// Modes:
//   FirstPerson - the camera IS the nurse's eyes (body hidden).
//   ThirdPerson - the camera floats behind and over the nurse's right shoulder,
//                 so her upper body is visible. It never leaves the room: if a
//                 wall is in the way, the camera slides closer to the nurse
//                 (and hides her if it ends up right behind her head).
//
// Game calls, once per frame (Camera member hook in Game::update):
//     m_camera.update(m_player, scene.bounds, dt);
// and toggles the mode with:
//     m_camera.toggleFirstThirdPerson();
//
// Game also relies on: setViewportSize(), getView(), getProjection(),
// getPosition() - keep those working.
// =============================================================================
#pragma once

#include <glm/glm.hpp>

class Player;
struct SceneBounds;

enum class CameraMode {
    FirstPerson,
    ThirdPerson
};

class Camera {
public:
    // ---- Third-person tuning (meters, seconds) -----------------------------
    static constexpr float TP_PIVOT_HEIGHT = 1.55f;     // point we orbit around (nurse's neck/head)
    static constexpr float TP_DISTANCE = 2.2f;          // how far behind the pivot
    static constexpr float TP_SHOULDER = 0.45f;         // shift to the right (over the shoulder)
    static constexpr float TP_HEIGHT = 0.25f;           // a bit above the pivot
    static constexpr float TP_WALL_MARGIN = 0.15f;      // keep the lens this far from walls
    static constexpr float TP_MIN_HEIGHT = 0.3f;        // never below the floor
    static constexpr float TP_MAX_HEIGHT = 2.9f;        // never above the ceiling (walls are 3.2 m)
    static constexpr float TP_FOLLOW_SHARPNESS = 12.0f; // higher = follows the nurse faster
    static constexpr float TP_HIDE_BODY_DISTANCE = 0.6f; // closer than this (backed into a
                                                         // wall) -> hide the nurse so we never
                                                         // see the inside of her head

    Camera(float fovDeg = 45.0f, float nearPlane = 0.05f, float farPlane = 200.0f);

    // Call when the window (framebuffer) size changes. Ignores 0 sizes
    // (minimized window) so the aspect ratio never becomes NaN/inf.
    void setViewportSize(int width, int height);

    // Main per-frame update: places the camera for the current mode and
    // shows/hides the nurse body when the mode changes. dt in seconds.
    void update(Player& player, const SceneBounds& bounds, float dt);

    // ---- Modes ---------------------------------------------------------------
    void setMode(CameraMode mode);
    CameraMode getMode() const { return m_mode; }
    void toggleFirstThirdPerson();
    const char* getModeName() const;

    // Skip the third-person smoothing on the next update (use after a
    // teleport, e.g. a scene switch, so the camera does not fly across the room).
    void snapNextFrame() { m_snap = true; }

    // ---- Building blocks (also usable by teammates) -----------------------
    // First-person: eye = player feet + eye height, looking along player front.
    void followFirstPerson(const Player& player);

    // Third-person: behind + over the right shoulder, kept inside `bounds`.
    // Smoothly follows the player (time-based, same feel at any frame rate).
    void followThirdPerson(const Player& player, const SceneBounds& bounds, float dt);

    // Generic: look from `eye` toward `target`.
    void lookAt(const glm::vec3& eye, const glm::vec3& target);

    const glm::mat4& getView() const { return m_view; }
    glm::mat4 getProjection() const;
    const glm::vec3& getPosition() const { return m_position; }
    glm::vec3 getFront() const { return m_front; }

    float getFov() const { return m_fovDeg; }
    void setFov(float fovDeg) { m_fovDeg = fovDeg; }
    float getAspect() const { return m_aspect; }

private:
    // Where the third-person camera WANTS to be this frame (inside the room).
    glm::vec3 thirdPersonEye(const Player& player, const SceneBounds& bounds) const;

    // Returns start + offset, cut short so it stops TP_WALL_MARGIN before any
    // wall and stays between the floor and ceiling limits. `start` must be inside.
    static glm::vec3 moveInsideRoom(const glm::vec3& start, const glm::vec3& offset,
                                    const SceneBounds& bounds);

    float m_fovDeg;
    float m_near;
    float m_far;
    float m_aspect = 16.0f / 9.0f;

    CameraMode m_mode = CameraMode::FirstPerson;
    bool m_modeChanged = true; // true so the first update() sets body visibility
    bool m_snap = true;        // jump straight to the target position once

    glm::vec3 m_position{ 0.0f };
    glm::vec3 m_front{ 0.0f, 0.0f, -1.0f };
    glm::mat4 m_view{ 1.0f };
};
