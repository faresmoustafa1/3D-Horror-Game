// =============================================================================
// ModelLibrary.cpp - Model cache keyed by (path + texture override).
// =============================================================================
#include "graphics/ModelLibrary.h"

#include "core/Paths.h"

#include <iostream>

Model* ModelLibrary::get(const std::string& relativePath, const std::string& textureOverride)
{
    const std::string key = relativePath + "|" + textureOverride;
    auto it = m_models.find(key);
    if (it != m_models.end()) {
        return it->second.get();
    }

    const std::string overrideFull = textureOverride.empty() ? "" : Paths::asset(textureOverride);
    auto model = std::make_unique<Model>(Paths::asset(relativePath), overrideFull);
    Model* raw = model.get();
    m_models[key] = std::move(model);
    return raw;
}

Model* ModelLibrary::add(const std::string& name, std::unique_ptr<Model> model)
{
    const std::string key = "#" + name; // '#' prefix: never clashes with file paths
    auto it = m_models.find(key);
    if (it != m_models.end()) {
        // Replacing it would leave other GameObjects with a dangling pointer.
        std::cerr << "[ModelLibrary] WARNING: a model named '" << name
                  << "' already exists; keeping the old one.\n";
        return it->second.get();
    }
    Model* raw = model.get();
    m_models[key] = std::move(model);
    return raw;
}
