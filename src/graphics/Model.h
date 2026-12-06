// =============================================================================
// Model.h - A 3D model = a list of Meshes, loaded from a file with Assimp
// (.obj / .fbx / .gltf / .glb), or built in code (ground, walls).
//
// Safety rules (the program never crashes because of an asset):
//   * File missing / unreadable  -> a 1x1x1 checker cube is used + warning.
//   * Mesh has no diffuse texture -> the checker texture is used + warning.
//   * Texture file missing        -> the checker texture is used + warning.
//
// Models are normally created through ModelLibrary (which avoids loading the
// same file twice) and shared by GameObjects through a plain Model* pointer.
// =============================================================================
#pragma once

#include "graphics/Mesh.h"

#include <glm/glm.hpp>

#include <string>
#include <vector>

struct aiScene;
struct aiMesh;
struct aiMaterial;
class Shader;

class Model {
public:
    // Load from a FULL file path (use Paths::asset to build it).
    // textureOverridePath (optional, FULL path): use this image for every mesh
    // instead of the material's texture. Handy for downloaded models that come
    // without a .mtl file or with broken texture paths.
    explicit Model(const std::string& fullPath, const std::string& textureOverridePath = "");

    // Build a model from meshes made in code (see Primitives.h).
    Model(std::vector<Mesh>&& meshes, const std::string& debugName,
          const glm::vec3& boundsMin, const glm::vec3& boundsMax);

    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;

    // Draws every mesh. The caller sets uModel/uView/uProjection first.
    void draw(const Shader& shader) const;

    // false if the file could not be loaded and the checker cube is shown instead.
    bool loadedFromFile() const { return m_loadedFromFile; }

    const std::string& name() const { return m_name; }
    size_t meshCount() const { return m_meshes.size(); }

    // Axis-aligned bounding box in the model's own (local) space.
    // Useful to scale a model to a real-world height (GameObject::scaleToHeight).
    const glm::vec3& boundsMin() const { return m_boundsMin; }
    const glm::vec3& boundsMax() const { return m_boundsMax; }
    glm::vec3 size() const { return m_boundsMax - m_boundsMin; }

private:
    void loadFromFile();
    void buildFallbackCube();
    void processMesh(const aiMesh* mesh, const aiScene* scene);
    GLuint findDiffuseTexture(const aiMaterial* material, const aiScene* scene);
    GLuint loadTextureNear(const std::string& texPathFromFile);

    std::vector<Mesh> m_meshes;
    std::string m_name;            // full path (or debug name) for messages
    std::string m_directory;       // folder of the model file, for texture lookup
    std::string m_textureOverride; // optional full path
    bool m_loadedFromFile = false;

    glm::vec3 m_boundsMin{ 0.0f };
    glm::vec3 m_boundsMax{ 0.0f };
};
