// =============================================================================
// Player.h - The nurse: position (feet on the floor), yaw/pitch, movement on
// the XZ plane, boundary clamping, and the 3D body model that turns to face
// where the player is looking (needed for the third-person camera later).
//
// Angle convention (same as the LearnOpenGL camera):
//   yaw   = -90 deg  -> looking toward -Z
//   yaw   =   0 deg  -> looking toward +X
//   pitch = +89 deg  -> looking almost straight up
// =============================================================================
#pragma once

#include "world/GameObject.h"

#include <glm/glm.hpp>

class Model;
class Shader;
struct SceneBounds;

// What the player WANTS to do this frame. Game fills this from the keyboard,
// so the Player class does not depend on GLFW (and tests can fake input).
// Each value is -1, 0 or +1 (or anything in between).
struct PlayerInput {
    float moveForward = 0.0f; // +1 = W,          -1 = S
    float moveRight = 0.0f;   // +1 = D,          -1 = A
    float turn = 0.0f;        // +1 = Right arrow, -1 = Left arrow
    float look = 0.0f;        // +1 = Up arrow,    -1 = Down arrow
};

class Player {
public:
    // ---- Tuning constants (meters, degrees, seconds) ----------------------
    static constexpr float MOVE_SPEED = 3.0f;      // m/s
    static constexpr float TURN_SPEED = 90.0f;     // deg/s (yaw)
    static constexpr float PITCH_SPEED = 60.0f;    // deg/s
    static constexpr float PITCH_LIMIT = 89.0f;    // deg, keeps lookAt stable
    static constexpr float EYE_HEIGHT = 1.6f;      // m above the feet
    static constexpr float BODY_RADIUS = 0.3f;     // m, keeps us off the walls
    static constexpr float BODY_HEIGHT = 1.7f;     // m, nurse model auto-scale

    enum class Footstep { None, Left, Right };

    Player();

    // Give the player its 3D body (the nurse model). May be nullptr.
    // modelYawOffsetDeg: extra rotation if the file does not face +Z.
    void setModel(Model* model, float modelYawOffsetDeg = 0.0f);

    // Teleport (used when switching scenes). Resets pitch to 0.
    void placeAt(const glm::vec3& feetPosition, float yawDeg);

    // Move the feet without changing where the player looks (used when
    // furniture pushes the player back). blocked = true counts as hitting a
    // boundary (BOUNDARY in the title, wall-thud sound).
    void pushTo(const glm::vec3& feetPosition, bool blocked);

    // Apply one frame of input. All movement is multiplied by dt.
    // The new position is clamped inside `bounds`.
    void update(const PlayerInput& input, float dt, const SceneBounds& bounds);

    // Draws the nurse body (if visible).
    void draw(const Shader& shader) const;

    // ---- Getters for teammates -------------------------------------------
    const glm::vec3& getPosition() const { return m_position; } // feet
    glm::vec3 getEyePosition() const;                            // feet + EYE_HEIGHT
    glm::vec3 getFront() const { return m_front; }               // look direction (with pitch)
    glm::vec3 getFlatFront() const { return m_flatFront; }       // walking direction (XZ only)
    glm::vec3 getRight() const { return m_right; }               // XZ only
    glm::vec3 getUp() const { return glm::vec3(0.0f, 1.0f, 0.0f); }
    float getYaw() const { return m_yaw; }
    float getPitch() const { return m_pitch; }

    // True if the player actually moved this frame (footstep sound, animations).
    bool isMovingThisFrame() const { return m_movedThisFrame; }
    Footstep footstepThisFrame() const { return m_footstep; }

    // True on every frame where movement was stopped by a boundary.
    bool hitBoundaryThisFrame() const { return m_hitBoundary; }
    // True only on the FIRST frame of touching a boundary (good for a sound).
    bool justHitBoundary() const { return m_hitBoundary && !m_hitBoundaryLastFrame; }

    // The nurse body. The camera member can hide it in first person:
    //   player.body().visible = false;
    GameObject& body() { return m_body; }
    const GameObject& body() const { return m_body; }

private:
    void updateVectors();
    void syncBody();

    glm::vec3 m_position{ 0.0f };
    float m_yaw = -90.0f;
    float m_pitch = 0.0f;

    glm::vec3 m_front{ 0.0f, 0.0f, -1.0f };
    glm::vec3 m_flatFront{ 0.0f, 0.0f, -1.0f };
    glm::vec3 m_right{ 1.0f, 0.0f, 0.0f };

    bool m_hitBoundary = false;
    bool m_hitBoundaryLastFrame = false;
    bool m_movedThisFrame = false;

    GameObject m_body;
    float m_modelYawOffset = 0.0f;
    Footstep m_footstep = Footstep::None;
    float m_walkPhase = 0.0f;
    float m_walkBlend = 0.0f;
    float m_walkYaw = 0.0f;
    float m_stepSign = 1.0f;
};
