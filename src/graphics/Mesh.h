// =============================================================================
// Mesh.h - One drawable piece of geometry on the GPU (VAO + VBO + EBO) with
// a single diffuse texture. A Model is a list of Meshes.
//
// Vertex layout (matches shaders/basic.vert):
//   location 0 : vec3 position
//   location 1 : vec3 normal
//   location 2 : vec2 texCoords
// =============================================================================
#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <vector>

class Shader;

struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texCoords;
};

class Mesh {
public:
    // diffuseTexture: an id from TextureCache (the Mesh does NOT delete it,
    // because the cache may share it with other meshes).
    Mesh(const std::vector<Vertex>& vertices,
         const std::vector<unsigned int>& indices,
         GLuint diffuseTexture);
    ~Mesh();

    // GPU buffers can't be copied, only moved.
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    // Binds the diffuse texture to unit 0 (uniform "uDiffuse") and draws.
    void draw(const Shader& shader) const;

    GLuint diffuseTexture() const { return m_diffuse; }
    void setDiffuseTexture(GLuint tex) { m_diffuse = tex; }

    unsigned int indexCount() const { return m_indexCount; }

private:
    void release();

    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLuint m_ebo = 0;
    unsigned int m_indexCount = 0;
    GLuint m_diffuse = 0;
};
