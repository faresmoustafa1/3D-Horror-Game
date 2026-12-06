// =============================================================================
// Primitives.cpp - Geometry for planes and boxes with tiled UVs.
// =============================================================================
#include "graphics/Primitives.h"

#include <vector>

namespace {

// Adds one rectangle (two triangles) to the vertex/index lists.
// corner = bottom-left corner, uAxis/vAxis = the two edges, normal = facing.
void addQuad(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
             const glm::vec3& corner, const glm::vec3& uAxis, const glm::vec3& vAxis,
             const glm::vec3& normal, float tileSize)
{
    const unsigned int start = static_cast<unsigned int>(vertices.size());
    const float uLen = glm::length(uAxis) / tileSize;
    const float vLen = glm::length(vAxis) / tileSize;

    vertices.push_back({ corner,                 normal, { 0.0f, 0.0f } });
    vertices.push_back({ corner + uAxis,         normal, { uLen, 0.0f } });
    vertices.push_back({ corner + uAxis + vAxis, normal, { uLen, vLen } });
    vertices.push_back({ corner + vAxis,         normal, { 0.0f, vLen } });

    // Counter-clockwise when looking at the front face.
    indices.insert(indices.end(), { start, start + 1, start + 2, start, start + 2, start + 3 });
}

} // namespace

namespace Primitives {

Mesh makePlane(float width, float depth, float tileSize, GLuint texture)
{
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    const float hw = width * 0.5f;
    const float hd = depth * 0.5f;
    // Corner at (-hw, 0, +hd); u goes toward +X, v toward -Z  -> normal +Y.
    addQuad(vertices, indices,
            { -hw, 0.0f, hd }, { width, 0.0f, 0.0f }, { 0.0f, 0.0f, -depth },
            { 0.0f, 1.0f, 0.0f }, tileSize);
    return Mesh(vertices, indices, texture);
}

Mesh makeBox(const glm::vec3& size, float tileSize, GLuint texture, bool baseAtZero)
{
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    const float x0 = -size.x * 0.5f, x1 = size.x * 0.5f;
    const float y0 = baseAtZero ? 0.0f : -size.y * 0.5f;
    const float y1 = y0 + size.y;
    const float z0 = -size.z * 0.5f, z1 = size.z * 0.5f;
    const glm::vec3 dx(size.x, 0, 0), dy(0, size.y, 0), dz(0, 0, size.z);

    addQuad(vertices, indices, { x0, y0, z1 },  dx,  dy, {  0,  0,  1 }, tileSize); // front  (+Z)
    addQuad(vertices, indices, { x1, y0, z0 }, -dx,  dy, {  0,  0, -1 }, tileSize); // back   (-Z)
    addQuad(vertices, indices, { x1, y0, z1 }, -dz,  dy, {  1,  0,  0 }, tileSize); // right  (+X)
    addQuad(vertices, indices, { x0, y0, z0 },  dz,  dy, { -1,  0,  0 }, tileSize); // left   (-X)
    addQuad(vertices, indices, { x0, y1, z1 },  dx, -dz, {  0,  1,  0 }, tileSize); // top    (+Y)
    addQuad(vertices, indices, { x0, y0, z0 },  dx,  dz, {  0, -1,  0 }, tileSize); // bottom (-Y)

    return Mesh(vertices, indices, texture);
}

} // namespace Primitives
