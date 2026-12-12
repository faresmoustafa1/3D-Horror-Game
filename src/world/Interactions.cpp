#include "world/Interactions.h"

#include "camera/Camera.h"
#include "player/Player.h"
#include "world/Scene.h"

#include <cmath>
#include <iostream>

namespace {
constexpr float ACTION_SECONDS = 2.0f;
constexpr float PI = 3.14159265f;

GameObject* nearestEligible(Scene& scene, const Player& player)
{
    GameObject* nearest = nullptr;
    float nearestDistance = 0.0f;
    for (const auto& prop : scene.objects) {
        if (!prop->interactive || !prop->visible) {
            continue;
        }
        const glm::vec3 offset = prop->focusCamTarget - player.getEyePosition();
        const float distance = glm::length(offset);
        if (distance <= 0.001f || distance > prop->interactRange ||
            glm::dot(player.getFront(), offset / distance) <
                std::cos(glm::radians(prop->interactAngleDeg))) {
            continue;
        }
        if (!nearest || distance < nearestDistance) {
            nearest = prop.get();
            nearestDistance = distance;
        }
    }
    return nearest;
}

void animate(GameObject& object, float progress)
{
    const float envelope = std::sin(PI * progress);
    switch (object.interaction) {
    case Interaction::Translate:
        object.position += object.motion * envelope;
        break;
    case Interaction::Rotate:
        object.rotation += object.motion * envelope * std::sin(3.0f * PI * progress);
        break;
    case Interaction::Scale:
        object.scale *= glm::vec3(1.0f) + object.motion * envelope;
        break;
    case Interaction::Color:
        object.tintColor = glm::mix(object.initialTint(), object.motion,
                                    envelope * (0.65f + 0.35f * std::cos(10.0f * PI * progress)));
        break;
    case Interaction::None:
        break;
    }
}
}

const GameObject* Interactions::update(Scene& scene, const Player& player, Camera& camera,
                                      bool pressed, bool horror, float dt)
{
    if (m_active && !camera.isFocusing()) {
        m_active = nullptr;
    }
    m_horrorTime = horror ? m_horrorTime + dt : 0.0f;
    for (const auto& prop : scene.objects) {
        if (!prop->interactive) {
            continue;
        }
        prop->resetToInitial();
        if (horror && prop.get() != m_active) {
            prop->position += prop->horrorDrift * (0.5f - 0.5f * std::cos(2.0f * m_horrorTime));
            prop->rotation += prop->horrorSway * std::sin(2.4f * m_horrorTime);
        }
    }

    m_available = camera.isFocusing() ? nullptr : nearestEligible(scene, player);
    if (pressed && m_available) {
        m_active = m_available;
        m_active->resetToInitial();
        m_available = nullptr;
        m_elapsed = 0.0f;
        camera.startFocus(*m_active);
        std::cout << "[Interaction] Started " << m_active->name << '\n';
    }

    // Start the animation once the camera has framed the object.
    if (!m_active || !camera.hasArrived() || dt <= 0.0f) return nullptr;

    const bool starting = m_elapsed == 0.0f;
    m_elapsed += dt;
    if (m_elapsed >= ACTION_SECONDS) {
        std::cout << "[Interaction] Reset " << m_active->name << '\n';
        camera.endFocus();
        return nullptr;
    }

    animate(*m_active, m_elapsed / ACTION_SECONDS);
    return starting ? m_active : nullptr;
}

void Interactions::reset(Scene& scene)
{
    for (const auto& prop : scene.objects) {
        if (prop->interactive) prop->resetToInitial();
    }
    m_active = nullptr;
    m_available = nullptr;
    m_elapsed = 0.0f;
    m_horrorTime = 0.0f;
}
