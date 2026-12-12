// =============================================================================
// Scene.cpp - Scene container: add, find, update and draw objects.
// =============================================================================
#include "world/Scene.h"

#include "graphics/Model.h"
#include "graphics/Shader.h"

#include <algorithm>
#include <iostream>

glm::vec3 Scene::pushOutOfProps(const glm::vec3& feet, float radius, float topOfBody) const
{
    glm::vec3 p = feet;
    // Two passes: being pushed out of one prop can push you into a neighbour.
    for (int pass = 0; pass < 2; ++pass) {
        for (const auto& object : objects) {
            if (!object->visible || !object->model) {
                continue;
            }
            // World-space bounding box from the 8 corners of the model's box.
            const glm::mat4 m = object->getModelMatrix();
            const glm::vec3 bMin = object->model->boundsMin();
            const glm::vec3 bMax = object->model->boundsMax();
            glm::vec3 lo(1e9f), hi(-1e9f);
            for (int i = 0; i < 8; ++i) {
                const glm::vec3 corner((i & 1) ? bMax.x : bMin.x,
                                       (i & 2) ? bMax.y : bMin.y,
                                       (i & 4) ? bMax.z : bMin.z);
                const glm::vec3 w = glm::vec3(m * glm::vec4(corner, 1.0f));
                lo = glm::min(lo, w);
                hi = glm::max(hi, w);
            }
            if (lo.y > topOfBody || hi.y < 0.05f) {
                continue; // above the head or flat on the floor: walk under / over it
            }
            // Footprint grown by the body radius; outside it = no contact.
            const float minX = lo.x - radius, maxX = hi.x + radius;
            const float minZ = lo.z - radius, maxZ = hi.z + radius;
            if (p.x <= minX || p.x >= maxX || p.z <= minZ || p.z >= maxZ) {
                continue;
            }
            // Inside: leave through the nearest side.
            const float toLeft = p.x - minX, toRight = maxX - p.x;
            const float toBack = p.z - minZ, toFront = maxZ - p.z;
            const float nearest = std::min({ toLeft, toRight, toBack, toFront });
            if (nearest == toLeft)       p.x = minX;
            else if (nearest == toRight) p.x = maxX;
            else if (nearest == toBack)  p.z = minZ;
            else                         p.z = maxZ;
        }
    }
    return p;
}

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
