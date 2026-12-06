// =============================================================================
// Input.cpp - Stores this frame's and last frame's key states.
// =============================================================================
#include "core/Input.h"

void Input::update(GLFWwindow* window)
{
    m_before = m_now;
    for (int key = GLFW_KEY_SPACE; key <= GLFW_KEY_LAST; ++key) {
        m_now[key] = glfwGetKey(window, key) == GLFW_PRESS;
    }
}

bool Input::isDown(int key) const
{
    return valid(key) && m_now[key];
}

bool Input::wasPressed(int key) const
{
    return valid(key) && m_now[key] && !m_before[key];
}

bool Input::wasReleased(int key) const
{
    return valid(key) && !m_now[key] && m_before[key];
}
