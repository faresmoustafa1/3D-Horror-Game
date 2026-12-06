// =============================================================================
// Player.cpp - Time-based movement, turning, pitch clamp and boundaries.
// =============================================================================
#include "player/Player.h"

#include "graphics/Model.h"
#include "graphics/Shader.h"
#include "world/Scene.h"

#include <algorithm>
#include <cmath>

Player::Player()
{
    m_body.name = "nurse";
    m_body.visible = false; // first-person by default; camera member decides
    updateVectors();
}

void Player::setModel(Model* model, float modelYawOffsetDeg)
{
    m_body.model = model;
    m_modelYawOffset = modelYawOffsetDeg;
    if (model) {
        m_body.scaleToHeight(BODY_HEIGHT);
    }
    syncBody();
}

void Player::placeAt(const glm::vec3& feetPosition, float yawDeg)
{
    m_position = glm::vec3(feetPosition.x, 0.0f, feetPosition.z);
    m_yaw = yawDeg;
    m_pitch = 0.0f;
    m_hitBoundary = false;
    m_hitBoundaryLastFrame = false;
    m_movedThisFrame = false;
    updateVectors();
    syncBody();
}

void Player::update(const PlayerInput& input, float dt, const SceneBounds& bounds)
{
    m_hitBoundaryLastFrame = m_hitBoundary;

    // ---- Turning (yaw) and looking up/down (pitch) -----------------------
    m_yaw += input.turn * TURN_SPEED * dt;
    m_yaw = std::fmod(m_yaw, 360.0f); // keep the number small
    m_pitch += input.look * PITCH_SPEED * dt;
    m_pitch = std::clamp(m_pitch, -PITCH_LIMIT, PITCH_LIMIT);
    updateVectors();

    // ---- Walking on the XZ plane -------------------------------------------
    glm::vec3 direction = m_flatFront * input.moveForward + m_right * input.moveRight;
    const float length = glm::length(direction);
    if (length > 1.0f) {
        direction /= length; // diagonal (W+D) is not faster than straight
    }
    const glm::vec3 oldPosition = m_position;
    m_position += direction * MOVE_SPEED * dt;
    m_position.y = 0.0f; // always on the floor

    // ---- Boundaries ----------------------------------------------------------
    bool clamped = false;
    m_position = bounds.clamp(m_position, BODY_RADIUS, clamped);
    m_hitBoundary = clamped;
    m_movedThisFrame = glm::length(m_position - oldPosition) > 0.00001f;

    syncBody();
}

void Player::draw(const Shader& shader) const
{
    m_body.draw(shader); // GameObject::draw checks visible + model
}

glm::vec3 Player::getEyePosition() const
{
    return m_position + glm::vec3(0.0f, EYE_HEIGHT, 0.0f);
}

void Player::updateVectors()
{
    const float yaw = glm::radians(m_yaw);
    const float pitch = glm::radians(m_pitch);

    m_front = glm::normalize(glm::vec3(std::cos(yaw) * std::cos(pitch),
                                       std::sin(pitch),
                                       std::sin(yaw) * std::cos(pitch)));
    m_flatFront = glm::normalize(glm::vec3(std::cos(yaw), 0.0f, std::sin(yaw)));
    m_right = glm::normalize(glm::cross(m_flatFront, glm::vec3(0.0f, 1.0f, 0.0f)));
}

void Player::syncBody()
{
    m_body.position = m_position;
    if (m_body.model) {
        m_body.placeOnFloor(0.0f);
    }
    // A model facing +Z must turn by (90 - yaw) degrees around Y to face
    // the direction (cos(yaw), 0, sin(yaw)). Check: yaw = -90 -> 180 deg -> faces -Z.
    m_body.rotation = glm::vec3(0.0f, 90.0f - m_yaw + m_modelYawOffset, 0.0f);
}
