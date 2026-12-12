// =============================================================================
// Objectives.h - The game's aim: "finish the night shift by inspecting every
// interactive object in both rooms" (4 in the Ward + 4 in the Operating Room).
//
// Header-only on purpose (no CMakeLists.txt change). It does not change the
// interaction code; it only watches Interactions::active() and remembers
// which objects have been inspected.
//
// Game uses it like this:
//     init():    for each scene  m_objectives.addScene(sceneAt(i), i);
//     update():  m_objectives.update(activeSceneIndex(), m_interactions);   (after interactions)
//     render():  pass m_objectives.statusLine() / isComplete() to the camera panel
// =============================================================================
#pragma once

#include "world/GameObject.h"
#include "world/Interactions.h"
#include "world/Scene.h"

#include <iostream>
#include <set>
#include <string>

class Objectives {
public:
    // Count the interactive objects of one scene (call once per scene at start).
    void addScene(const Scene& scene, int sceneIndex)
    {
        for (const auto& object : scene.objects) {
            if (object->interactive) {
                m_targets.insert(key(sceneIndex, object->name));
            }
        }
    }

    // Call every frame after Interactions::update(). An object counts as
    // inspected as soon as its interaction starts.
    void update(int sceneIndex, const Interactions& interactions)
    {
        const GameObject* active = interactions.active();
        if (!active) {
            return;
        }
        const std::string id = key(sceneIndex, active->name);
        if (m_targets.count(id) && m_inspected.insert(id).second) {
            std::cout << "[Objective] Inspected " << active->label() << " (" << done() << "/"
                      << total() << ")\n";
            if (isComplete()) {
                std::cout << "[Objective] Night shift complete - every object inspected!\n";
            }
        }
    }

    int done() const { return static_cast<int>(m_inspected.size()); }
    int total() const { return static_cast<int>(m_targets.size()); }
    bool isComplete() const { return total() > 0 && done() >= total(); }

    // One line for the on-screen panel.
    std::string statusLine() const
    {
        if (total() == 0) {
            return "";
        }
        if (isComplete()) {
            return "Night shift complete! All " + std::to_string(total()) + " objects inspected.";
        }
        return "Goal: inspect every object (E)  -  " + std::to_string(done()) + " / " +
               std::to_string(total()) + " done";
    }

private:
    static std::string key(int sceneIndex, const std::string& name)
    {
        return std::to_string(sceneIndex) + ":" + name;
    }

    std::set<std::string> m_targets;   // every interactive object, "scene:name"
    std::set<std::string> m_inspected; // the ones already inspected
};
