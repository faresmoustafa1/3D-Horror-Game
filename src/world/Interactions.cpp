#include "world/Interactions.h"

#include "camera/Camera.h"
#include "player/Player.h"
#include "world/Scene.h"

#include <cmath>
#include <iostream>

namespace {
constexpr float ACTION_SECONDS = 2.0f;
constexpr float HORROR_FADE_SECONDS = 0.8f; // horror prop motion fades in/out over this time
constexpr float PI = 3.14159265f;

// True if SceneFactory gave this prop something to do in horror mode.
bool hasHorrorMotion(const GameObject& prop)
{
    return prop.horrorDrift != glm::vec3(0.0f) || prop.horrorSway != glm::vec3(0.0f);
}

GameObject* nearestEligible(Scene& scene, const Player& player)
{
    GameObject* nearest = nullptr;
    float nearestDistance = 0.0f;
    for (const auto& prop : scene.objects) {
        if (!prop->interactive || !prop->visible) {
            continue;
        }
        // Measured on the floor plane (ignores height and looking up/down), so
        // standing close and FACING an object is enough - also for floor-level
        // props (bucket) and ceiling-mounted ones (surgical lamp).
        glm::vec3 offset = prop->focusCamTarget - player.getPosition();
        offset.y = 0.0f;
        const float distance = glm::length(offset);
        if (distance > prop->interactRange) {
            continue;
        }
        // Right next to / under the object any facing counts; otherwise it must
        // be within the object's own viewing angle.
        constexpr float ALWAYS_IN_VIEW_DISTANCE = 0.45f;
        if (distance > ALWAYS_IN_VIEW_DISTANCE &&
            glm::dot(player.getFlatFront(), offset / distance) <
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
    // Horror motion fades in when H is pressed and fades OUT when it is turned
    // off (props glide back to rest instead of snapping). Time-based.
    const float fadeStep = dt / HORROR_FADE_SECONDS;
    m_horrorBlend = horror ? std::min(1.0f, m_horrorBlend + fadeStep)
                           : std::max(0.0f, m_horrorBlend - fadeStep);
    m_horrorTime = m_horrorBlend > 0.0f ? m_horrorTime + dt : 0.0f;
    for (size_t i = 0; i < scene.objects.size(); ++i) {
        GameObject& prop = *scene.objects[i];
        // Interactive props AND any prop given horror motion in SceneFactory
        // are recomputed from their rest pose every frame.
        if (!prop.interactive && !hasHorrorMotion(prop)) {
            continue;
        }
        prop.resetToInitial();
        if (m_horrorBlend > 0.0f && &prop != m_active) {
            // Each prop gets its own phase so they creep out of sync (more unsettling
            // than everything moving together). Both curves start at 0 when horror begins.
            const float t = m_horrorTime;
            const float phase = 1.3f * static_cast<float>(i);
            const float drift = 0.5f - 0.5f * std::cos(2.0f * t);           // 0 -> 1 -> 0 ...
            const float sway = std::sin(2.4f * t + phase) - std::sin(phase); // starts at 0
            prop.position += prop.horrorDrift * (drift * m_horrorBlend);
            prop.rotation += prop.horrorSway * (0.5f * sway * m_horrorBlend);
        }
    }

    m_available = camera.isFocusing() ? nullptr : nearestEligible(scene, player);
    if (pressed && m_available) {
        m_active = m_available;
        m_active->resetToInitial();
        m_available = nullptr;
        m_elapsed = 0.0f;
        camera.startFocus(*m_active);
        std::cout << "[Interaction] Started " << m_active->label() << '\n';
    }

    // Start the animation once the camera has framed the object.
    if (!m_active || !camera.hasArrived() || dt <= 0.0f) return nullptr;

    const bool starting = m_elapsed == 0.0f;
    m_elapsed += dt;
    if (m_elapsed >= ACTION_SECONDS) {
        std::cout << "[Interaction] Reset " << m_active->label() << '\n';
        camera.endFocus();
        return nullptr;
    }

    animate(*m_active, m_elapsed / ACTION_SECONDS);
    return starting ? m_active : nullptr;
}

void Interactions::reset(Scene& scene)
{
    for (const auto& prop : scene.objects) {
        if (prop->interactive || hasHorrorMotion(*prop)) prop->resetToInitial();
    }
    m_active = nullptr;
    m_available = nullptr;
    m_elapsed = 0.0f;
    m_horrorTime = 0.0f;
    m_horrorBlend = 0.0f; // the new room's props fade in if horror is still on
}
