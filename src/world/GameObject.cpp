// =============================================================================
// GameObject.cpp - Model matrix, initial-state reset, and drawing.
// =============================================================================
#include "world/GameObject.h"

#include "graphics/Model.h"
#include "graphics/Shader.h"

#include <glm/gtc/matrix_transform.hpp>

GameObject::GameObject(const std::string& name_, Model* model_,
                       const glm::vec3& position_,
                       const glm::vec3& rotationDeg_,
                       const glm::vec3& scale_)
    : name(name_), model(model_), position(position_), rotation(rotationDeg_), scale(scale_)
{
    saveInitialState();
}

glm::mat4 GameObject::getModelMatrix() const
{
    glm::mat4 m(1.0f);
    // T
    m = glm::translate(m, position);
    // R = Ry * Rx * Rz
    m = glm::rotate(m, glm::radians(rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
    m = glm::rotate(m, glm::radians(rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
    m = glm::rotate(m, glm::radians(rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
    // S
    m = glm::scale(m, scale);
    return m;
}

GameObject& GameObject::scaleToHeight(float meters)
{
    if (model && model->size().y > 0.0001f) {
        scale = glm::vec3(meters / model->size().y);
    }
    return *this;
}

GameObject& GameObject::placeOnFloor(float floorY)
{
    if (model) {
        position.y = floorY - model->boundsMin().y * scale.y;
    }
    return *this;
}

void GameObject::saveInitialState()
{
    m_initialPosition = position;
    m_initialRotation = rotation;
    m_initialScale = scale;
    m_initialTint = tintColor;
}

void GameObject::resetToInitial()
{
    position = m_initialPosition;
    rotation = m_initialRotation;
    scale = m_initialScale;
    tintColor = m_initialTint;
}

void GameObject::draw(const Shader& shader) const
{
    if (!visible || !model) {
        return;
    }
    shader.setMat4("uModel", getModelMatrix());
    shader.setVec3("uTint", tintColor);
    shader.setVec3("uEmission", emission);
    model->draw(shader);
}
