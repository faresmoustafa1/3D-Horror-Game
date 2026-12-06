// =============================================================================
// Camera.cpp - First-person and third-person camera (glm::lookAt view +
// glm::perspective projection). See Camera.h for the overview.
// =============================================================================
#include "camera/Camera.h"

#include "player/Player.h"
#include "world/Scene.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace {
// Shrinks `t` so that  start + offset * t  stays between lo and hi on one axis.
// (Used to stop the third-person camera before it goes through a wall.)
void limitAxis(float start, float offset, float lo, float hi, float& t)
{
    if (offset > 0.0001f) {
        t = std::min(t, (hi - start) / offset);
    } else if (offset < -0.0001f) {
        t = std::min(t, (lo - start) / offset);
    }
}
} // namespace

Camera::Camera(float fovDeg, float nearPlane, float farPlane)
    : m_fovDeg(fovDeg), m_near(nearPlane), m_far(farPlane)
{
}

void Camera::setViewportSize(int width, int height)
{
    if (width > 0 && height > 0) {
        m_aspect = static_cast<float>(width) / static_cast<float>(height);
    }
}

// -----------------------------------------------------------------------------
// Per-frame update
// -----------------------------------------------------------------------------
void Camera::update(Player& player, const SceneBounds& bounds, float dt)
{
    // Show the nurse only when we are NOT inside her head. Done only when the
    // mode changes, so Part A's B debug key still works in between.
    if (m_modeChanged) {
        player.body().visible = (m_mode == CameraMode::ThirdPerson);
        m_modeChanged = false;
    }

    switch (m_mode) {
    case CameraMode::FirstPerson:
        followFirstPerson(player);
        // Third person will glide out from the eyes, so no snap is needed.
        m_snap = false;
        break;
    case CameraMode::ThirdPerson: {
        followThirdPerson(player, bounds, dt);
        // A wall pushed the camera right up to the nurse: hide her for now
        // (she reappears as soon as there is room again).
        const glm::vec3 pivot = player.getPosition() + glm::vec3(0.0f, TP_PIVOT_HEIGHT, 0.0f);
        player.body().visible = glm::distance(m_position, pivot) >= TP_HIDE_BODY_DISTANCE;
        break;
    }
    }
}

// -----------------------------------------------------------------------------
// Modes
// -----------------------------------------------------------------------------
void Camera::setMode(CameraMode mode)
{
    if (mode != m_mode) {
        m_mode = mode;
        m_modeChanged = true;
    }
}

void Camera::toggleFirstThirdPerson()
{
    setMode(m_mode == CameraMode::FirstPerson ? CameraMode::ThirdPerson
                                              : CameraMode::FirstPerson);
}

const char* Camera::getModeName() const
{
    switch (m_mode) {
    case CameraMode::FirstPerson: return "First person";
    case CameraMode::ThirdPerson: return "Third person";
    }
    return "Unknown";
}

// -----------------------------------------------------------------------------
// First person
// -----------------------------------------------------------------------------
void Camera::followFirstPerson(const Player& player)
{
    const glm::vec3 eye = player.getEyePosition();
    lookAt(eye, eye + player.getFront());
}

// -----------------------------------------------------------------------------
// Third person
// -----------------------------------------------------------------------------
glm::vec3 Camera::thirdPersonEye(const Player& player, const SceneBounds& bounds) const
{
    // Orbit point: the nurse's neck/head.
    const glm::vec3 pivot = player.getPosition() + glm::vec3(0.0f, TP_PIVOT_HEIGHT, 0.0f);

    // Done in two moves so a wall BEHIND her only shortens the distance and
    // never the shoulder shift (she stays on the left of the screen):
    //   1. from the pivot, over the right shoulder and a little higher;
    //   2. from there, straight back (opposite of where she looks, so looking
    //      down lifts the camera up).
    // Each move stops early at the walls, floor or ceiling. The pivot is always
    // inside (the player is clamped 0.3 m from the walls), so the result is too.
    const glm::vec3 shoulder = moveInsideRoom(
        pivot, player.getRight() * TP_SHOULDER + glm::vec3(0.0f, TP_HEIGHT, 0.0f), bounds);
    return moveInsideRoom(shoulder, -player.getFront() * TP_DISTANCE, bounds);
}

glm::vec3 Camera::moveInsideRoom(const glm::vec3& start, const glm::vec3& offset,
                                 const SceneBounds& bounds)
{
    float t = 1.0f; // 1 = the whole move fits, 0.5 = only half of it, ...
    limitAxis(start.x, offset.x, bounds.minX + TP_WALL_MARGIN, bounds.maxX - TP_WALL_MARGIN, t);
    limitAxis(start.z, offset.z, bounds.minZ + TP_WALL_MARGIN, bounds.maxZ - TP_WALL_MARGIN, t);
    limitAxis(start.y, offset.y, TP_MIN_HEIGHT, TP_MAX_HEIGHT, t);
    t = std::max(t, 0.0f);
    return start + offset * t;
}

void Camera::followThirdPerson(const Player& player, const SceneBounds& bounds, float dt)
{
    const glm::vec3 target = thirdPersonEye(player, bounds);

    glm::vec3 eye;
    if (m_snap) {
        eye = target;
        m_snap = false;
    } else {
        // Exponential smoothing: moves the same fraction per second at any
        // frame rate. Both ends are inside the room (a box), so every point
        // in between is too.
        const float blend = 1.0f - std::exp(-TP_FOLLOW_SHARPNESS * dt);
        eye = glm::mix(m_position, target, blend);
    }

    // Look the same way the nurse looks; she stays left of the screen center.
    lookAt(eye, eye + player.getFront());
}

// -----------------------------------------------------------------------------
// Generic helpers
// -----------------------------------------------------------------------------
void Camera::lookAt(const glm::vec3& eye, const glm::vec3& target)
{
    m_position = eye;
    const glm::vec3 dir = target - eye;
    if (glm::length(dir) > 0.0001f) {
        m_front = glm::normalize(dir);
    }
    m_view = glm::lookAt(eye, eye + m_front, glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 Camera::getProjection() const
{
    return glm::perspective(glm::radians(m_fovDeg), m_aspect, m_near, m_far);
}
