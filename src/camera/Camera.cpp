// =============================================================================
// Camera.cpp - glm::lookAt view + glm::perspective projection.
// =============================================================================
#include "camera/Camera.h"

#include "player/Player.h"

#include <glm/gtc/matrix_transform.hpp>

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

void Camera::followFirstPerson(const Player& player)
{
    const glm::vec3 eye = player.getEyePosition();
    lookAt(eye, eye + player.getFront());
}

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
