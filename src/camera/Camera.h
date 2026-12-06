// =============================================================================
// Camera.h - TEMPORARY camera so Part A can be tested.
//
// It only knows how to give a first-person view from the player's eyes.
// Camera member: replace the body of update...() or this whole class with the
// real camera system (first/third person, inspect view, ImGui controls).
// Game only calls: setViewportSize(), followFirstPerson(), getView(),
// getProjection(), getPosition() - keep those and nothing else breaks.
// =============================================================================
#pragma once

#include <glm/glm.hpp>

class Player;

class Camera {
public:
    Camera(float fovDeg = 45.0f, float nearPlane = 0.05f, float farPlane = 200.0f);

    // Call when the window (framebuffer) size changes. Ignores 0 sizes
    // (minimized window) so the aspect ratio never becomes NaN/inf.
    void setViewportSize(int width, int height);

    // First-person: eye = player feet + eye height, looking along player front.
    void followFirstPerson(const Player& player);

    // Generic: look from `eye` toward `target` (for camera teammates).
    void lookAt(const glm::vec3& eye, const glm::vec3& target);

    const glm::mat4& getView() const { return m_view; }
    glm::mat4 getProjection() const;
    const glm::vec3& getPosition() const { return m_position; }
    glm::vec3 getFront() const { return m_front; }

    float getFov() const { return m_fovDeg; }
    void setFov(float fovDeg) { m_fovDeg = fovDeg; }
    float getAspect() const { return m_aspect; }

private:
    float m_fovDeg;
    float m_near;
    float m_far;
    float m_aspect = 16.0f / 9.0f;

    glm::vec3 m_position{ 0.0f };
    glm::vec3 m_front{ 0.0f, 0.0f, -1.0f };
    glm::mat4 m_view{ 1.0f };
};
