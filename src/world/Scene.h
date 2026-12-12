// =============================================================================
// Scene.h - One level of the game (the Ward or the Operating Room):
// a ground, room walls, the placed objects, the walkable boundaries, where the
// player spawns, and the lights.
//
// Objects are stored as std::unique_ptr<GameObject> (not plain GameObject)
// so teammates can add SUBCLASSES with their own update() (animations) and
// so pointers to objects stay valid when more objects are added.
// =============================================================================
#pragma once

#include "world/GameObject.h"

#include <glm/glm.hpp>

#include <memory>
#include <string>
#include <vector>

class Shader;
class Model;

// Walkable area on the XZ plane. The player is clamped inside it.
struct SceneBounds {
    float minX = -5.0f;
    float maxX = 5.0f;
    float minZ = -5.0f;
    float maxZ = 5.0f;

    // Returns p moved inside the bounds (shrunk by `margin` on every side).
    // `wasClamped` is set to true if p had to be moved.
    glm::vec3 clamp(const glm::vec3& p, float margin, bool& wasClamped) const;

    float width() const { return maxX - minX; }
    float depth() const { return maxZ - minZ; }
    glm::vec3 center() const { return { (minX + maxX) * 0.5f, 0.0f, (minZ + maxZ) * 0.5f }; }
};

// Scene light settings used by the shader in normal and horror modes.
struct LightPlaceholder {
    enum class Type { Point, Spot, Directional };
    Type type = Type::Point;
    glm::vec3 position{ 0.0f, 2.8f, 0.0f };
    glm::vec3 direction{ 0.0f, -1.0f, 0.0f };
    glm::vec3 color{ 1.0f };
    float intensity = 1.0f;
    float innerCutoffDeg = 15.0f; // spot lights only
    float outerCutoffDeg = 25.0f; // spot lights only
    bool enabled = true;
};

class Scene {
public:
    explicit Scene(const std::string& name);

    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    // ---- Data ------------------------------------------------------------
    std::string name;
    std::vector<std::unique_ptr<GameObject>> objects; // the imported props
    GameObject ground;                                  // the floor the player walks on
    std::vector<std::unique_ptr<GameObject>> walls;     // room shell (not counted as props)
    SceneBounds bounds;
    glm::vec3 playerStart{ 0.0f };
    float playerStartYaw = -90.0f;                      // degrees; -90 = looking toward -Z
    glm::vec3 clearColor{ 0.02f, 0.02f, 0.03f };        // background color
    GameObject* ceilingFixture = nullptr;                // owned by walls
    glm::vec3 moonWindowCenter{ 0.0f };
    glm::vec2 moonWindowHalfSize{ 0.0f };                 // height (Y), width (Z)
    std::vector<LightPlaceholder> lights;               // directional, point and spot lights

    // ---- Building ----------------------------------------------------------
    // Add a plain object. Returns it so you can keep configuring it.
    GameObject& addObject(const std::string& objName, Model* model,
                          const glm::vec3& position,
                          const glm::vec3& rotationDeg = glm::vec3(0.0f),
                          const glm::vec3& scale = glm::vec3(1.0f));

    // Add any GameObject subclass (e.g. an animated door).
    GameObject& addObject(std::unique_ptr<GameObject> object);

    // Call once after all objects are placed: stores everyone's initial state.
    void finishSetup();

    // ---- Queries -----------------------------------------------------------
    GameObject* find(const std::string& objName);             // nullptr if not found
    const GameObject* find(const std::string& objName) const;

    // ---- Per-frame -----------------------------------------------------------
    void update(float dt);                  // calls update(dt) on every object
    void draw(const Shader& shader) const;  // ground + walls + objects
    void resetAllObjects();                 // every object back to its initial state

    // ---- Collision -------------------------------------------------------------
    // Pushes a circle (the player: feet position + radius) out of every prop's
    // floor footprint (its bounding box in the world, recomputed each call so
    // moving props still block). Props hanging higher than `topOfBody` (e.g.
    // the ceiling-mounted surgical lamp) are ignored. Returns the new position.
    glm::vec3 pushOutOfProps(const glm::vec3& feet, float radius, float topOfBody) const;
};
