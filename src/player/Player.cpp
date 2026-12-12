// =============================================================================
// Player.cpp - Time-based movement, turning, pitch clamp and boundaries.
// =============================================================================
#include "player/Player.h"

#include "graphics/Model.h"
#include "graphics/Shader.h"
#include "world/Scene.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#include <algorithm>
#include <cmath>

namespace {
constexpr float PI = 3.14159265f;
constexpr float WALK_CYCLE_METERS = 1.37f;
constexpr float STANCE_FRACTION = 0.57f;

// Joint heights are in local units of the existing, one-unit-tall nurse mesh.
// IMPORTANT: the walk cycle (these numbers, the leg/arm sizes below and the
// masks in shaders/basic.vert walkPose) is hand-fitted to THIS exact model,
// assets/models/player/nurse.glb. If the nurse model is ever replaced, these
// values must be re-measured, or the legs/arms will bend in the wrong places.
// (A checker-cube fallback is never deformed: draw() checks loadedFromFile().)
constexpr float HIP_Y = 0.49f;
constexpr float KNEE_Y = 0.255f;
constexpr float ANKLE_Y = 0.037f;

glm::vec3 footOffset(float phase, float blend, float direction)
{
    if (phase < STANCE_FRACTION) {
        const float progress = phase / STANCE_FRACTION;
        return {0.0f, 0.0f, glm::mix(0.22f, -0.22f, progress) * blend * direction};
    }
    const float progress = (phase - STANCE_FRACTION) / (1.0f - STANCE_FRACTION);
    return {0.0f, std::sin(PI * progress) * 0.085f * blend,
            glm::mix(-0.22f, 0.22f, glm::smoothstep(0.0f, 1.0f, progress)) * blend * direction};
}

glm::mat4 boneTransform(glm::vec3 restStart, glm::vec3 restEnd,
                        glm::vec3 posedStart, glm::vec3 posedEnd)
{
    const glm::vec3 from = glm::normalize(restEnd - restStart);
    const glm::vec3 to = glm::normalize(posedEnd - posedStart);
    const auto rotation = glm::normalize(glm::quat(1.0f + glm::dot(from, to), glm::cross(from, to)));
    return glm::translate(glm::mat4(1), posedStart) * glm::mat4_cast(rotation) *
           glm::translate(glm::mat4(1), -restStart);
}

void uploadLeg(const Shader& shader, float side, glm::vec3 foot, float bodyDrop,
               const char* thighUniform, const char* shinUniform, const char* footUniform)
{
    const float x = side * 0.054f;
    const glm::vec3 hip(x, HIP_Y, -0.017f);
    const glm::vec3 knee(x, KNEE_Y, 0.004f);
    const glm::vec3 ankle(x, ANKLE_Y, -0.024f);
    const glm::vec3 posedHip = hip - glm::vec3(0, bodyDrop, 0);
    const glm::vec3 posedAnkle = ankle + foot;
    const float upperLength = glm::distance(hip, knee);
    const float lowerLength = glm::distance(knee, ankle);
    const glm::vec3 toAnkle = posedAnkle - posedHip;
    const float reach = glm::clamp(glm::length(toAnkle), 0.01f,
                                    upperLength + lowerLength - 0.0001f);
    const glm::vec3 axis = glm::normalize(toAnkle);
    const glm::vec3 forward(0, 0, 1);
    const glm::vec3 bend = glm::normalize(forward - axis * glm::dot(forward, axis));
    const float along = (upperLength * upperLength - lowerLength * lowerLength + reach * reach) /
                        (2.0f * reach);
    const float away = std::sqrt(glm::max(0.0f, upperLength * upperLength - along * along));
    const glm::vec3 posedKnee = posedHip + axis * along + bend * away;
    shader.setMat4(thighUniform, boneTransform(hip, knee, posedHip, posedKnee));
    shader.setMat4(shinUniform, boneTransform(knee, ankle, posedKnee, posedAnkle));
    shader.setMat4(footUniform, glm::translate(glm::mat4(1), foot));
}

glm::mat4 armTransform(float side, float swing, float bodyDrop)
{
    const glm::vec3 shoulder(side * 0.091f, 0.755f, -0.015f);
    return glm::translate(glm::mat4(1), shoulder - glm::vec3(0, bodyDrop, 0)) *
           glm::rotate(glm::mat4(1), -side * swing, glm::vec3(1, 0, 0)) *
           glm::translate(glm::mat4(1), -shoulder);
}
} // namespace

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
    m_walkPhase = m_walkBlend = m_walkYaw = 0.0f;
    m_footstep = Footstep::None;
    m_stepSign = 1.0f;
    m_pitch = 0.0f;
    m_hitBoundary = false;
    m_hitBoundaryLastFrame = false;
    m_movedThisFrame = false;
    updateVectors();
    syncBody();
}

void Player::pushTo(const glm::vec3& feetPosition, bool blocked)
{
    m_position = glm::vec3(feetPosition.x, 0.0f, feetPosition.z);
    if (blocked) {
        m_hitBoundary = true;
    }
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
    const glm::vec3 displacement = m_position - oldPosition;
    const float distance = glm::length(displacement);
    m_movedThisFrame = distance > 0.00001f;

    const float blendStep = glm::min(1.0f, dt * 12.0f);
    m_walkBlend = glm::mix(m_walkBlend, m_movedThisFrame ? 1.0f : 0.0f, blendStep);
    if (m_walkBlend < 0.01f) {
        m_walkBlend = 0.0f;
        m_walkPhase = 0.0f;
        m_walkYaw = 0.0f;
    }
    m_footstep = Footstep::None;
    if (m_movedThisFrame) {
        const bool wasLeftStep = m_walkPhase < 0.5f;
        m_walkPhase = std::fmod(m_walkPhase + distance / WALK_CYCLE_METERS, 1.0f);
        const bool leftStep = m_walkPhase < 0.5f;
        if (leftStep != wasLeftStep) m_footstep = leftStep ? Footstep::Left : Footstep::Right;
        const float forward = glm::dot(m_flatFront, displacement);
        const float lateral = -glm::dot(m_right, displacement);
        m_stepSign = forward < -0.05f * distance ? -1.0f : 1.0f;
        const float travelYaw = glm::degrees(std::atan2(lateral * m_stepSign,
                                                      forward * m_stepSign));
        const float bodyYaw = glm::clamp(travelYaw, -90.0f, 90.0f);
        m_walkYaw = glm::mix(m_walkYaw, bodyYaw, blendStep);
    }

    syncBody();
}

void Player::draw(const Shader& shader) const
{
    if (!m_body.visible || !m_body.model) {
        return;
    }
    const bool walking = m_walkBlend > 0.0f && m_body.model->loadedFromFile();
    if (walking) {
        const glm::vec3 left = footOffset(m_walkPhase, m_walkBlend, m_stepSign);
        const glm::vec3 right = footOffset(std::fmod(m_walkPhase + 0.5f, 1.0f),
                                          m_walkBlend, m_stepSign);
        // Keep both legs within reach of their targets as the stride gets wider.
        const float furthest = glm::max(std::abs(left.z), std::abs(right.z));
        constexpr float reach = 0.447f;
        const float bodyDrop = glm::max(0.0f, HIP_Y - ANKLE_Y -
                                                std::sqrt(reach * reach - furthest * furthest)) *
                               glm::smoothstep(0.0f, 0.35f, m_walkBlend);
        shader.setInt("uWalkActive", 1);
        shader.setFloat("uWalkBlend", m_walkBlend);
        shader.setFloat("uWalkDrop", bodyDrop);
        uploadLeg(shader, -1.0f, left, bodyDrop, "uLeftThigh", "uLeftShin", "uLeftFoot");
        uploadLeg(shader, 1.0f, right, bodyDrop, "uRightThigh", "uRightShin", "uRightFoot");
        const float swing = std::cos(m_walkPhase * 2.0f * PI) * 0.29f * m_walkBlend * m_stepSign;
        shader.setMat4("uLeftArm", armTransform(-1.0f, swing, bodyDrop));
        shader.setMat4("uRightArm", armTransform(1.0f, swing, bodyDrop));
    }
    m_body.draw(shader);
    if (walking) shader.setInt("uWalkActive", 0);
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
    m_body.rotation = glm::vec3(0.0f, 90.0f - m_yaw + m_modelYawOffset + m_walkYaw * m_walkBlend, 0.0f);
}
