// =============================================================================
// Model.cpp - Assimp model loading with safe fallbacks.
// =============================================================================
#include "graphics/Model.h"

#include "core/Paths.h"
#include "graphics/Primitives.h"
#include "graphics/Shader.h"
#include "graphics/Texture.h"

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <limits>

namespace fs = std::filesystem;

Model::Model(const std::string& fullPath, const std::string& textureOverridePath)
    : m_name(fullPath), m_textureOverride(textureOverridePath)
{
    m_directory = fs::path(fullPath).parent_path().generic_string();
    loadFromFile();
}

Model::Model(std::vector<Mesh>&& meshes, const std::string& debugName,
             const glm::vec3& boundsMin, const glm::vec3& boundsMax)
    : m_meshes(std::move(meshes)), m_name(debugName),
      m_boundsMin(boundsMin), m_boundsMax(boundsMax)
{
}

void Model::draw(const Shader& shader) const
{
    for (const Mesh& mesh : m_meshes) {
        mesh.draw(shader);
    }
}

void Model::loadFromFile()
{
    if (!Paths::fileExists(m_name)) {
        std::cerr << "[Model] WARNING: file not found '" << m_name
                  << "'. Showing a checker cube instead.\n";
        buildFallbackCube();
        return;
    }

    Assimp::Importer importer;
    // Triangulate             : OpenGL draws triangles.
    // GenSmoothNormals        : create normals if the file has none.
    // JoinIdenticalVertices   : smaller index buffers.
    // PreTransformVertices    : bake every node's transform into the vertices,
    //                           so multi-part models (FBX!) appear assembled.
    // NOTE: no aiProcess_FlipUVs - textures are flipped once in Texture.cpp.
    const unsigned int flags = aiProcess_Triangulate
                             | aiProcess_GenSmoothNormals
                             | aiProcess_JoinIdenticalVertices
                             | aiProcess_PreTransformVertices
                             | aiProcess_ValidateDataStructure;
    const aiScene* scene = importer.ReadFile(m_name, flags);

    if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || scene->mNumMeshes == 0) {
        std::cerr << "[Model] WARNING: Assimp could not load '" << m_name << "': "
                  << importer.GetErrorString() << ". Showing a checker cube instead.\n";
        buildFallbackCube();
        return;
    }

    m_boundsMin = glm::vec3(std::numeric_limits<float>::max());
    m_boundsMax = glm::vec3(std::numeric_limits<float>::lowest());

    // After PreTransformVertices every mesh is already in model space,
    // so we can simply walk the flat mesh list.
    for (unsigned int i = 0; i < scene->mNumMeshes; ++i) {
        processMesh(scene->mMeshes[i], scene);
    }

    if (m_meshes.empty()) {
        std::cerr << "[Model] WARNING: '" << m_name << "' contains no triangle meshes.\n";
        buildFallbackCube();
        return;
    }

    m_loadedFromFile = true;
    const glm::vec3 s = size();
    std::cout << "[Model] Loaded " << m_name << " (" << m_meshes.size() << " meshes, size "
              << s.x << " x " << s.y << " x " << s.z << ")\n";
}

void Model::buildFallbackCube()
{
    m_meshes.clear();
    // 1x1x1 box standing on y = 0, so it sits on the floor like a real prop.
    m_meshes.push_back(Primitives::makeBox(glm::vec3(1.0f), 1.0f, TextureCache::checker(), true));
    m_boundsMin = glm::vec3(-0.5f, 0.0f, -0.5f);
    m_boundsMax = glm::vec3(0.5f, 1.0f, 0.5f);
    m_loadedFromFile = false;
}

void Model::processMesh(const aiMesh* mesh, const aiScene* scene)
{
    // Only triangle meshes (skip point/line meshes some exporters add).
    if (!(mesh->mPrimitiveTypes & aiPrimitiveType_TRIANGLE)) {
        return;
    }

    std::vector<Vertex> vertices;
    vertices.reserve(mesh->mNumVertices);

    const bool hasUV = mesh->HasTextureCoords(0);
    if (!hasUV) {
        std::cerr << "[Model] WARNING: a mesh in '" << m_name
                  << "' has no texture coordinates; its texture will look flat.\n";
    }

    for (unsigned int i = 0; i < mesh->mNumVertices; ++i) {
        Vertex v{};
        v.position = glm::vec3(mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z);
        v.normal = mesh->HasNormals()
            ? glm::vec3(mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z)
            : glm::vec3(0.0f, 1.0f, 0.0f);
        v.texCoords = hasUV
            ? glm::vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y)
            : glm::vec2(0.0f);
        vertices.push_back(v);

        m_boundsMin = glm::min(m_boundsMin, v.position);
        m_boundsMax = glm::max(m_boundsMax, v.position);
    }

    std::vector<unsigned int> indices;
    indices.reserve(static_cast<size_t>(mesh->mNumFaces) * 3);
    for (unsigned int f = 0; f < mesh->mNumFaces; ++f) {
        const aiFace& face = mesh->mFaces[f];
        if (face.mNumIndices != 3) {
            continue; // degenerate after triangulation: skip
        }
        indices.push_back(face.mIndices[0]);
        indices.push_back(face.mIndices[1]);
        indices.push_back(face.mIndices[2]);
    }

    GLuint texture = 0;
    if (!m_textureOverride.empty()) {
        texture = TextureCache::load(m_textureOverride);
    } else {
        const aiMaterial* material = (mesh->mMaterialIndex < scene->mNumMaterials)
            ? scene->mMaterials[mesh->mMaterialIndex]
            : nullptr;
        texture = findDiffuseTexture(material, scene);
    }

    m_meshes.emplace_back(vertices, indices, texture);
}

GLuint Model::findDiffuseTexture(const aiMaterial* material, const aiScene* scene)
{
    if (!material) {
        std::cerr << "[Model] WARNING: mesh without material in '" << m_name << "'. Using checker.\n";
        return TextureCache::checker();
    }

    // OBJ/FBX store the color map as DIFFUSE, glTF (PBR) as BASE_COLOR.
    const aiTextureType types[] = { aiTextureType_DIFFUSE, aiTextureType_BASE_COLOR };
    for (aiTextureType type : types) {
        if (material->GetTextureCount(type) == 0) {
            continue;
        }
        aiString texPath;
        if (material->GetTexture(type, 0, &texPath) != AI_SUCCESS) {
            continue;
        }

        // Embedded texture (common in .glb and some .fbx files)?
        if (const aiTexture* embedded = scene->GetEmbeddedTexture(texPath.C_Str())) {
            const std::string key = m_name + "*" + texPath.C_Str();
            if (embedded->mHeight == 0) {
                // Compressed (PNG/JPG...): mWidth is the size in bytes.
                return TextureCache::loadFromMemory(
                    key, reinterpret_cast<const unsigned char*>(embedded->pcData),
                    static_cast<int>(embedded->mWidth));
            }
            // Uncompressed: aiTexel is stored as B,G,R,A.
            const int w = static_cast<int>(embedded->mWidth);
            const int h = static_cast<int>(embedded->mHeight);
            std::vector<unsigned char> rgba(static_cast<size_t>(w) * h * 4);
            for (int i = 0; i < w * h; ++i) {
                rgba[i * 4 + 0] = embedded->pcData[i].r;
                rgba[i * 4 + 1] = embedded->pcData[i].g;
                rgba[i * 4 + 2] = embedded->pcData[i].b;
                rgba[i * 4 + 3] = embedded->pcData[i].a;
            }
            return TextureCache::loadFromRGBA(key, rgba.data(), w, h);
        }

        return loadTextureNear(texPath.C_Str());
    }

    aiString matName;
    material->Get(AI_MATKEY_NAME, matName);
    std::cerr << "[Model] WARNING: material '" << matName.C_Str() << "' in '" << m_name
              << "' has no diffuse texture. Using checker (every model must be textured!).\n";
    return TextureCache::checker();
}

GLuint Model::loadTextureNear(const std::string& texPathFromFile)
{
    // Exporters write paths in many styles: "tex\\bed.png", "C:/Users/x/bed.png",
    // "./bed.png"... Try a few sensible places, in order.
    std::string cleaned = texPathFromFile;
    std::replace(cleaned.begin(), cleaned.end(), '\\', '/');
    const std::string fileName = fs::path(cleaned).filename().generic_string();

    const std::string candidates[] = {
        (fs::path(m_directory) / cleaned).generic_string(),               // relative to the model
        (fs::path(m_directory) / fileName).generic_string(),              // next to the model
        (fs::path(m_directory) / "textures" / fileName).generic_string(), // model/textures/
        Paths::asset("textures/" + fileName),                             // assets/textures/
    };
    for (const std::string& candidate : candidates) {
        if (Paths::fileExists(candidate)) {
            return TextureCache::load(candidate);
        }
    }

    std::cerr << "[Model] WARNING: texture '" << texPathFromFile << "' used by '" << m_name
              << "' was not found. Using checker.\n";
    return TextureCache::checker();
}
