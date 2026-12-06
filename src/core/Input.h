// =============================================================================
// Input.h - Keyboard state with EDGE DETECTION.
//
//   isDown(key)      : true every frame while the key is held   (movement)
//   wasPressed(key)  : true only on the ONE frame the key went down (toggles,
//                      scene switching, "press E to interact")
//   wasReleased(key) : true only on the frame the key went up
//
// It polls GLFW once per frame instead of installing a key callback, so it
// never conflicts with Dear ImGui's own GLFW callbacks.
// =============================================================================
#pragma once

#include <GLFW/glfw3.h>

#include <array>

class Input {
public:
    // Call exactly once per frame, right after glfwPollEvents().
    void update(GLFWwindow* window);

    bool isDown(int key) const;
    bool wasPressed(int key) const;
    bool wasReleased(int key) const;

private:
    static bool valid(int key) { return key >= GLFW_KEY_SPACE && key <= GLFW_KEY_LAST; }

    std::array<bool, GLFW_KEY_LAST + 1> m_now{};
    std::array<bool, GLFW_KEY_LAST + 1> m_before{};
};
