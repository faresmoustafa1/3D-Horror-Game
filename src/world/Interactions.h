#pragma once

class Camera;
class GameObject;
class Player;
class Scene;

class Interactions {
public:
    // Returns the prop on the frame its animation starts.
    const GameObject* update(Scene& scene, const Player& player, Camera& camera, bool pressed,
                             bool horror, float dt);
    void reset(Scene& scene);
    const GameObject* available() const { return m_available; }
    const GameObject* active() const { return m_active; }

private:
    GameObject* m_available = nullptr;
    GameObject* m_active = nullptr;
    float m_elapsed = 0.0f;
    float m_horrorTime = 0.0f;
    float m_horrorBlend = 0.0f; // 0 = props at rest, 1 = full horror motion (fades)
};
