// =============================================================================
// Scene.cpp - Scene container: add, find, update and draw objects.
// =============================================================================
#include "world/Scene.h"

#include "graphics/Shader.h"

#include <algorithm>
#include <iostream>

glm::vec3 SceneBounds::clamp(const glm::vec3& p, float margin, bool& wasClamped) const
{
    glm::vec3 result = p;
    // If the room is smaller than 2*margin, keep the player in the middle.
    const float loX = std::min(minX + margin, (minX + maxX) * 0.5f);
    const float hiX = std::max(maxX - margin, (minX + maxX) * 0.5f);
    const float loZ = std::min(minZ + margin, (minZ + maxZ) * 0.5f);
    const float hiZ = std::max(maxZ - margin, (minZ + maxZ) * 0.5f);

    result.x = std::clamp(p.x, loX, hiX);
    result.z = std::clamp(p.z, loZ, hiZ);
    wasClamped = (result.x != p.x) || (result.z != p.z);
    return result;
}

Scene::Scene(const std::string& name_)
    : name(name_)
{
}

GameObject& Scene::addObject(const std::string& objName, Model* model,
                             const glm::vec3& position,
                             const glm::vec3& rotationDeg,
                             const glm::vec3& scale)
{
    return addObject(std::make_unique<GameObject>(objName, model, position, rotationDeg, scale));
}

GameObject& Scene::addObject(std::unique_ptr<GameObject> object)
{
    if (find(object->name)) {
        std::cerr << "[Scene] WARNING: '" << name << "' already has an object named '"
                  << object->name << "'. Names should be unique.\n";
    }
    objects.push_back(std::move(object));
    return *objects.back();
}

void Scene::finishSetup()
{
    ground.saveInitialState();
    for (auto& wall : walls) {
        wall->saveInitialState();
    }
    for (auto& obj : objects) {
        obj->saveInitialState();
    }
}

GameObject* Scene::find(const std::string& objName)
{
    for (auto& obj : objects) {
        if (obj->name == objName) {
            return obj.get();
        }
    }
    return nullptr;
}

const GameObject* Scene::find(const std::string& objName) const
{
    for (const auto& obj : objects) {
        if (obj->name == objName) {
            return obj.get();
        }
    }
    return nullptr;
}

void Scene::update(float dt)
{
    for (auto& obj : objects) {
        obj->update(dt);
    }
}

void Scene::draw(const Shader& shader) const
{
    ground.draw(shader);
    for (const auto& wall : walls) {
        wall->draw(shader);
    }
    for (const auto& obj : objects) {
        obj->draw(shader);
    }
}

void Scene::resetAllObjects()
{
    for (auto& obj : objects) {
        obj->resetToInitial();
    }
}
