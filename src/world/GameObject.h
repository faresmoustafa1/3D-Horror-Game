// =============================================================================
// GameObject.h - One thing placed in a scene: a Model plus its OWN transform
// (position, rotation, scale). Every object gets its own model matrix:
//
//     modelMatrix = T * R * S
//     R = Ry(yaw) * Rx(pitch) * Rz(roll)   (rotation is stored in DEGREES)
//
// It also remembers its INITIAL state so it can be reset after an interaction,
// and it carries placeholder fields that teammates will use later.
//
// To animate an object, derive from GameObject and override update(dt), then
// add it with Scene::addObject(std::make_unique<MyObject>(...)).
// =============================================================================
#pragma once

#include <glm/glm.hpp>

#include <string>

class Model;
class Shader;

enum class Interaction { None, Translate, Rotate, Scale, Color };

class GameObject {
public:
    GameObject() = default;
    GameObject(const std::string& name, Model* model,
               const glm::vec3& position,
               const glm::vec3& rotationDeg = glm::vec3(0.0f),
               const glm::vec3& scale = glm::vec3(1.0f));
    virtual ~GameObject() = default;

    // ---- Core data (Part A) ------------------------------------------------
    std::string name;             // unique inside a scene, e.g. "hospital_bed"
    std::string displayName;      // shown to the player, e.g. "Hospital bed" ("" = use name)
    const std::string& label() const { return displayName.empty() ? name : displayName; }
    Model* model = nullptr;       // NOT owned (ModelLibrary owns it)
    glm::vec3 position{ 0.0f };   // world position (meters)
    glm::vec3 rotation{ 0.0f };   // Euler angles in degrees: x = pitch, y = yaw, z = roll
    glm::vec3 scale{ 1.0f };
    glm::vec3 tintColor{ 1.0f };  // multiplied with the texture color (white = no change)
    glm::vec3 emission{ 0.0f };   // light added by luminous surfaces
    bool visible = true;

    // ---- Placeholders for teammates (defaults only, NO logic here) ---------
    // Interaction member: decide which objects can be used and from where.
    bool interactive = false;
    Interaction interaction = Interaction::None;
    glm::vec3 motion{ 0.0f };       // offset, degrees, scale delta, or target tint
    glm::vec3 horrorDrift{ 0.0f };  // meters from rest
    glm::vec3 horrorSway{ 0.0f };   // degrees from rest
    float interactRange = 2.0f;        // meters
    float interactAngleDeg = 30.0f;    // max angle between player front and object
    // Camera member: where the camera flies to when this object is inspected.
    glm::vec3 focusCamPos{ 0.0f };
    glm::vec3 focusCamTarget{ 0.0f };

    // ---- Transform ---------------------------------------------------------
    glm::mat4 getModelMatrix() const;

    // Uniformly scale so the model is `meters` tall (uses the model's bounding box).
    // Great for downloaded models that are in centimeters or random units.
    GameObject& scaleToHeight(float meters);

    // Move the object up/down so the lowest point of the model touches floorY.
    // Call AFTER setting scale. Assumes no pitch/roll rotation.
    GameObject& placeOnFloor(float floorY = 0.0f);

    // ---- Initial state (for resetting after interactions) -------------------
    void saveInitialState();   // remember current position/rotation/scale/tint
    void resetToInitial();     // go back to the remembered state
    const glm::vec3& initialPosition() const { return m_initialPosition; }
    const glm::vec3& initialRotation() const { return m_initialRotation; }
    const glm::vec3& initialScale() const { return m_initialScale; }
    const glm::vec3& initialTint() const { return m_initialTint; }

    // ---- Per-frame -----------------------------------------------------------
    // Override in a subclass to animate (door swinging, monitor blinking...).
    virtual void update(float dt) { (void)dt; }

    // Sets uModel and uTint, then draws the model. Does nothing if invisible.
    virtual void draw(const Shader& shader) const;

private:
    glm::vec3 m_initialPosition{ 0.0f };
    glm::vec3 m_initialRotation{ 0.0f };
    glm::vec3 m_initialScale{ 1.0f };
    glm::vec3 m_initialTint{ 1.0f };
};
