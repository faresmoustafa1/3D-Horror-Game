// =============================================================================
// Camera.cpp - First-person, third-person and overview (Top / Front / Side)
// cameras, plus the focus glide used by interactions
// (glm::lookAt view + glm::perspective projection). See Camera.h.
// =============================================================================
#include "camera/Camera.h"

#include "graphics/Model.h"
#include "player/Player.h"
#include "world/GameObject.h"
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

// Normalizes v, or returns `fallback` if v is (almost) zero.
glm::vec3 safeNormalize(const glm::vec3& v, const glm::vec3& fallback)
{
    const float len = glm::length(v);
    return len > 0.0001f ? v / len : fallback;
}

const glm::vec3 WORLD_UP(0.0f, 1.0f, 0.0f);

// Smooth "random-looking" wobble in [-1, 1]: a slow sway plus a faster
// tremble. Three sine waves with unrelated frequencies never line up, so the
// motion does not visibly repeat. `seed` gives each axis its own curve.
float wobble(float t, float seed)
{
    return 0.55f * std::sin(1.7f * t + seed)
         + 0.30f * std::sin(7.3f * t + 2.0f * seed)
         + 0.15f * std::sin(19.1f * t + 3.0f * seed);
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
void Camera::update(Player& player, Scene& scene, float dt)
{
    // First person: hide the nurse once when we enter the mode, so Part A's
    // B debug key still works while in first person.
    if (m_modeChanged) {
        if (m_mode == CameraMode::FirstPerson) {
            player.body().visible = false;
        }
        m_modeChanged = false;
    }

    // 1. The normal camera of the current mode.
    switch (m_mode) {
    case CameraMode::FirstPerson:
        followFirstPerson(player);
        // If we switch to third person, it glides out from the eyes.
        m_tpEye = m_position;
        m_snap = false;
        break;
    case CameraMode::ThirdPerson:
        followThirdPerson(player, scene.bounds, dt);
        break;
    case CameraMode::Top:
    case CameraMode::Front:
    case CameraMode::Side:
        followOverview(scene);
        break;
    }

    // 2. Interaction focus: blend from that camera toward the object.
    if (m_focusActive) {
        applyFocus(dt);
    }

    // 3. Horror / jump-scare shake on top of whatever the camera is doing.
    applyShake(dt);

    // 4. Nurse body.
    if (m_focusActive && m_focusBlend >= FOCUS_HIDE_BODY_BLEND) {
        // Mid-glide the camera may fly straight through her: hide her until
        // the camera is almost back.
        player.body().visible = false;
    } else if (m_mode == CameraMode::ThirdPerson) {
        // Hidden only if a wall pushed the camera right behind her head.
        const glm::vec3 pivot = player.getPosition() + glm::vec3(0.0f, TP_PIVOT_HEIGHT, 0.0f);
        player.body().visible = glm::distance(m_position, pivot) >= TP_HIDE_BODY_DISTANCE;
    } else if (isOverview()) {
        player.body().visible = true; // so you can see where the player walks
    }
    // (First person: hidden when the mode starts / a focus ends, see above.)

    // 5. Remove walls / ceiling the camera is outside of.
    updateWallVisibility(scene);
}

// -----------------------------------------------------------------------------
// Modes
// -----------------------------------------------------------------------------
bool Camera::isOverviewMode(CameraMode mode)
{
    return mode == CameraMode::Top || mode == CameraMode::Front || mode == CameraMode::Side;
}

void Camera::setMode(CameraMode mode)
{
    if (mode == m_mode) {
        return;
    }
    // Coming back from an overview: that camera was outside the room, so
    // jump straight behind the nurse instead of gliding through a wall.
    if (isOverviewMode(m_mode) && !isOverviewMode(mode)) {
        m_snap = true;
    }
    // Remember the last navigation mode, so V can return to it later.
    if (!isOverviewMode(mode)) {
        m_lastNavMode = mode;
    }
    m_mode = mode;
    m_modeChanged = true;
}

void Camera::toggleFirstThirdPerson()
{
    const CameraMode current = isOverview() ? m_lastNavMode : m_mode;
    setMode(current == CameraMode::FirstPerson ? CameraMode::ThirdPerson
                                               : CameraMode::FirstPerson);
}

void Camera::perspectiveButton()
{
    if (isOverview()) {
        setMode(m_lastNavMode); // back to normal navigation
    } else {
        toggleFirstThirdPerson();
    }
}

const char* Camera::getModeName() const
{
    switch (m_mode) {
    case CameraMode::FirstPerson: return "First person";
    case CameraMode::ThirdPerson: return "Third person";
    case CameraMode::Top:         return "Top view";
    case CameraMode::Front:       return "Front view";
    case CameraMode::Side:        return "Side view";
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

    if (m_snap) {
        m_tpEye = target;
        m_snap = false;
    } else {
        // Exponential smoothing: moves the same fraction per second at any
        // frame rate. Both ends are inside the room (a box), so every point
        // in between is too. m_tpEye is kept separately from the final camera
        // so a focus glide on top of it does not disturb the smoothing.
        const float blend = 1.0f - std::exp(-TP_FOLLOW_SHARPNESS * dt);
        m_tpEye = glm::mix(m_tpEye, target, blend);
    }

    // Look the same way the nurse looks; she stays left of the screen center.
    lookAt(m_tpEye, m_tpEye + player.getFront());
}

// -----------------------------------------------------------------------------
// Overview: Top / Front / Side
// -----------------------------------------------------------------------------
float Camera::roomHeight(const Scene& scene)
{
    for (const auto& wall : scene.walls) {
        if (wall->name == "ceiling") {
            return wall->position.y;
        }
    }
    return OV_DEFAULT_ROOM_HEIGHT;
}

void Camera::followOverview(const Scene& scene)
{
    // 1. Which way the camera looks, and which way is "up" on the screen.
    const float elevation = glm::radians(OV_ELEVATION_DEG);
    glm::vec3 dir;
    glm::vec3 up = WORLD_UP;
    switch (m_mode) {
    case CameraMode::Top:
        dir = glm::vec3(0.0f, -1.0f, 0.0f);   // straight down
        up = glm::vec3(0.0f, 0.0f, -1.0f);    // north (-Z) is the top of the screen
        break;
    case CameraMode::Front:                   // from the south, looking north and a bit down
        dir = glm::vec3(0.0f, -std::sin(elevation), -std::cos(elevation));
        break;
    case CameraMode::Side:                    // from the east, looking west and a bit down
        dir = glm::vec3(-std::cos(elevation), -std::sin(elevation), 0.0f);
        break;
    default:
        return;
    }

    // 2. The box we must fit on screen: the room from floor to ceiling,
    //    plus a little padding so the walls are not cut at the edges.
    const SceneBounds& b = scene.bounds;
    const glm::vec3 lo(b.minX - OV_PADDING, 0.0f, b.minZ - OV_PADDING);
    const glm::vec3 hi(b.maxX + OV_PADDING, roomHeight(scene), b.maxZ + OV_PADDING);
    const glm::vec3 center = (lo + hi) * 0.5f;

    // 3. Camera axes (screen right / screen up) for that direction.
    const glm::vec3 right = glm::normalize(glm::cross(dir, up));
    const glm::vec3 screenUp = glm::cross(right, dir);

    // 4. Back away from the center until all 8 corners of the box are inside
    //    the view. A corner at (x, y) on screen and `depth` in front of the
    //    center fits when |x| <= (dist + depth) * tan(half fov) - so we need
    //    dist >= |x| / tan(half fov) - depth, for both directions.
    const float tanV = std::tan(glm::radians(m_fovDeg) * 0.5f);
    const float tanH = tanV * m_aspect;
    float dist = 0.0f;
    for (int i = 0; i < 8; ++i) {
        const glm::vec3 corner((i & 1) ? hi.x : lo.x,
                               (i & 2) ? hi.y : lo.y,
                               (i & 4) ? hi.z : lo.z);
        const glm::vec3 rel = corner - center;
        const float depth = glm::dot(rel, dir);
        dist = std::max(dist, std::abs(glm::dot(rel, right)) / tanH - depth);
        dist = std::max(dist, std::abs(glm::dot(rel, screenUp)) / tanV - depth);
    }

    lookAt(center - dir * dist, center, up);
}

// -----------------------------------------------------------------------------
// Focus (interactions)
// -----------------------------------------------------------------------------
void Camera::startFocus(const glm::vec3& eye, const glm::vec3& target)
{
    m_focusEye = eye;
    // A target equal to the eye has no direction: look forward instead.
    m_focusTarget = glm::length(target - eye) > 0.0001f ? target : eye + glm::vec3(0.0f, 0.0f, -1.0f);
    m_focusActive = true;
    m_focusLeaving = false; // keeps the current weight, so a return turns around smoothly
}

void Camera::startFocus(const GameObject& obj)
{
    startFocus(obj.focusCamPos, obj.focusCamTarget);
}

void Camera::endFocus()
{
    if (m_focusActive) {
        m_focusLeaving = true;
    }
}

void Camera::cancelFocus()
{
    m_focusActive = false;
    m_focusLeaving = false;
    m_focusWeight = 0.0f;
    m_focusBlend = 0.0f;
    m_modeChanged = true; // re-apply first-person body hiding
}

void Camera::applyFocus(float dt)
{
    // Weight goes 0 -> 1 on the way in and 1 -> 0 on the way back, at a
    // fixed speed (time-based).
    const float step = dt / FOCUS_TRANSITION_TIME;
    if (m_focusLeaving) {
        m_focusWeight -= step;
        if (m_focusWeight <= 0.0f) {
            cancelFocus(); // fully back: the normal camera (already placed) stays
            return;
        }
    } else {
        m_focusWeight = std::min(1.0f, m_focusWeight + step);
    }

    // Smoothstep easing: starts and ends gently instead of jerking.
    const float w = m_focusWeight;
    const float s = w * w * (3.0f - 2.0f * w);
    m_focusBlend = s;

    // Blend the normal camera (m_position / m_front / m_up, placed this frame)
    // toward the focus pose: position, look direction and up vector.
    const glm::vec3 focusDir = glm::normalize(m_focusTarget - m_focusEye);
    const glm::vec3 eye = glm::mix(m_position, m_focusEye, s);
    const glm::vec3 dir = safeNormalize(glm::mix(m_front, focusDir, s), focusDir);
    glm::vec3 up = safeNormalize(glm::mix(m_up, WORLD_UP, s), WORLD_UP);
    // lookAt breaks if "up" is parallel to the view direction (looking
    // straight up/down): pick another up in that case.
    if (std::abs(glm::dot(dir, up)) > 0.999f) {
        up = std::abs(dir.y) > 0.9f ? glm::vec3(0.0f, 0.0f, -1.0f) : WORLD_UP;
    }
    lookAt(eye, eye + dir, up);
}

void Camera::autoFocusPose(const GameObject& obj, const glm::vec3& viewerPos,
                           const SceneBounds& bounds, glm::vec3& outEye, glm::vec3& outTarget) const
{
    // Center and size of the object (bounding box of its model, scaled and
    // rotated by its model matrix). Without a model: a 0.5 m box at its position.
    glm::vec3 center = obj.position + glm::vec3(0.0f, 0.25f, 0.0f);
    float radius = 0.4f;
    if (obj.model) {
        const glm::vec3 localCenter = (obj.model->boundsMin() + obj.model->boundsMax()) * 0.5f;
        center = glm::vec3(obj.getModelMatrix() * glm::vec4(localCenter, 1.0f));
        radius = 0.5f * glm::length(obj.model->size() * obj.scale);
    }

    // Stand on the viewer's side of the object, a bit above it, at a distance
    // where its bounding sphere fills most of the view.
    const glm::vec3 toViewer = safeNormalize(
        glm::vec3(viewerPos.x - center.x, 0.0f, viewerPos.z - center.z), glm::vec3(0.0f, 0.0f, 1.0f));
    const float dist = radius / std::sin(glm::radians(m_fovDeg) * 0.5f) * FOCUS_FILL;
    glm::vec3 eye = center + toViewer * dist + glm::vec3(0.0f, radius * 0.5f, 0.0f);

    // Keep it inside the room.
    eye.x = std::clamp(eye.x, bounds.minX + TP_WALL_MARGIN, bounds.maxX - TP_WALL_MARGIN);
    eye.z = std::clamp(eye.z, bounds.minZ + TP_WALL_MARGIN, bounds.maxZ - TP_WALL_MARGIN);
    eye.y = std::clamp(eye.y, TP_MIN_HEIGHT, TP_MAX_HEIGHT);

    outEye = eye;
    outTarget = center;
}

// -----------------------------------------------------------------------------
// Shake (horror)
// -----------------------------------------------------------------------------
void Camera::setHorrorMode(bool on)
{
    if (on && !m_horror) {
        shake(HORROR_JOLT_STRENGTH, HORROR_JOLT_TIME); // startle when horror begins
    }
    m_horror = on;
}

void Camera::shake(float strength, float seconds)
{
    if (seconds <= 0.0f || strength <= 0.0f) {
        return;
    }
    // What is left of the current one-off shake; keep whichever is stronger.
    float remaining = 0.0f;
    if (m_kickTime < m_kickDuration) {
        const float r = 1.0f - m_kickTime / m_kickDuration;
        remaining = m_kickStrength * r * r;
    }
    if (strength >= remaining) {
        m_kickStrength = strength;
        m_kickDuration = seconds;
        m_kickTime = 0.0f;
    }
}

void Camera::applyShake(float dt)
{
    m_shakeTime += dt;

    // Horror shake fades in / out at a fixed speed instead of popping.
    const float target = m_horror ? HORROR_SHAKE_LEVEL : 0.0f;
    const float step = SHAKE_FADE_SPEED * dt;
    m_horrorLevel = (m_horrorLevel < target) ? std::min(target, m_horrorLevel + step)
                                             : std::max(target, m_horrorLevel - step);

    // One-off shake dies out quadratically (strong at first, then settles).
    float kick = 0.0f;
    if (m_kickTime < m_kickDuration) {
        m_kickTime += dt;
        const float r = std::max(0.0f, 1.0f - m_kickTime / m_kickDuration);
        kick = m_kickStrength * r * r;
    }

    m_shakeStrength = m_horrorLevel + kick;
    if (m_shakeStrength <= 0.0001f) {
        return;
    }

    // Small rotations (yaw, pitch, roll) and a tiny movement of the camera.
    const float t = m_shakeTime;
    const float maxAngle = glm::radians(SHAKE_MAX_ANGLE_DEG) * m_shakeStrength;
    const float yaw = wobble(t, 0.0f) * maxAngle;
    const float pitch = wobble(t, 1.7f) * maxAngle;
    const float roll = wobble(t, 3.1f) * maxAngle * 0.6f;
    const glm::vec3 offset = glm::vec3(wobble(t, 4.3f), wobble(t, 5.9f), wobble(t, 7.7f))
                           * (SHAKE_MAX_OFFSET * m_shakeStrength);

    // Rotate the look direction and the up vector around the camera's own axes.
    const glm::vec3 right = safeNormalize(glm::cross(m_front, m_up), glm::vec3(1.0f, 0.0f, 0.0f));
    const glm::vec3 camUp = glm::cross(right, m_front);
    const glm::mat4 turn = glm::rotate(glm::mat4(1.0f), yaw, camUp)
                         * glm::rotate(glm::mat4(1.0f), pitch, right);
    const glm::vec3 front = glm::normalize(glm::vec3(turn * glm::vec4(m_front, 0.0f)));
    glm::vec3 up = glm::vec3(turn * glm::vec4(camUp, 0.0f));
    up = glm::vec3(glm::rotate(glm::mat4(1.0f), roll, front) * glm::vec4(up, 0.0f));

    const glm::vec3 eye = m_position + offset;
    lookAt(eye, eye + front, up);
}

// -----------------------------------------------------------------------------
// Walls
// -----------------------------------------------------------------------------
void Camera::updateWallVisibility(Scene& scene) const
{
    // A camera outside the room looks at the OUTSIDE of a wall / the ceiling:
    // hide exactly those, so the room is always visible. Inside the room
    // (first/third person, focus) everything is shown.
    const SceneBounds& b = scene.bounds;
    const glm::vec3& eye = m_position;
    const float ceilingY = roomHeight(scene);
    for (auto& wall : scene.walls) {
        bool hide = false;
        if (wall->name == "ceiling" || wall->name == "ceiling_fixture") hide = eye.y > ceilingY - 0.01f;
        else if (wall->name == "wall_north") hide = eye.z < b.minZ;
        else if (wall->name == "wall_south") hide = eye.z > b.maxZ;
        else if (wall->name == "wall_west")  hide = eye.x < b.minX;
        else if (wall->name == "wall_east")  hide = eye.x > b.maxX;
        wall->visible = !hide;
    }
}

// -----------------------------------------------------------------------------
// Generic helpers
// -----------------------------------------------------------------------------
void Camera::lookAt(const glm::vec3& eye, const glm::vec3& target)
{
    lookAt(eye, target, WORLD_UP);
}

void Camera::lookAt(const glm::vec3& eye, const glm::vec3& target, const glm::vec3& up)
{
    m_position = eye;
    const glm::vec3 dir = target - eye;
    if (glm::length(dir) > 0.0001f) {
        m_front = glm::normalize(dir);
    }
    m_up = up;
    m_view = glm::lookAt(eye, eye + m_front, up);
}

glm::mat4 Camera::getProjection() const
{
    return glm::perspective(glm::radians(m_fovDeg), m_aspect, m_near, m_far);
}
