// =============================================================================
// ModelLibrary.h - Owns every Model in the game and makes sure each file is
// loaded only once. GameObjects keep a plain (non-owning) Model* pointer that
// stays valid until the library is cleared at shutdown.
//
//   Model* bed = library.get("models/ward/hospital_bed/hospital_bed.obj");
// =============================================================================
#pragma once

#include "graphics/Model.h"

#include <memory>
#include <string>
#include <unordered_map>

class ModelLibrary {
public:
    // relativePath is relative to assets/ (e.g. "models/ward/bed.obj").
    // textureOverride (optional) is also relative to assets/
    // (e.g. "textures/ward/bed_diffuse.png").
    Model* get(const std::string& relativePath, const std::string& textureOverride = "");

    // Store a model built in code (ground, walls...) under a unique name.
    Model* add(const std::string& name, std::unique_ptr<Model> model);

    size_t size() const { return m_models.size(); }

    // Free all GPU data. Call before the OpenGL context is destroyed.
    void clear() { m_models.clear(); }

private:
    std::unordered_map<std::string, std::unique_ptr<Model>> m_models;
};
