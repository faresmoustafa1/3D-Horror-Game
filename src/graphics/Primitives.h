// =============================================================================
// Primitives.h - Simple meshes built in code: the floor plane, room walls and
// the "missing model" cube. UVs are in world units / tileSize so textures
// repeat (tile) instead of stretching.
// =============================================================================
#pragma once

#include "graphics/Mesh.h"

#include <glm/glm.hpp>

namespace Primitives {

// Flat floor on the XZ plane, centered at the origin, normal pointing up (+Y).
// tileSize = how many meters one copy of the texture covers.
Mesh makePlane(float width, float depth, float tileSize, GLuint texture);

// Box with the given size (meters). If baseAtZero, it spans y = 0..size.y
// (stands on the floor), otherwise it is centered on the origin.
Mesh makeBox(const glm::vec3& size, float tileSize, GLuint texture, bool baseAtZero);

} // namespace Primitives
