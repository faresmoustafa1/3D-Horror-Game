// =============================================================================
// Texture.h - Loads image files into OpenGL textures, with a cache so the same
// file is never uploaded twice, and a magenta/black "missing" checker texture
// that is used whenever a file is missing (the program never crashes on this).
//
// Image flipping: stb_image returns the TOP row first, OpenGL expects the
// BOTTOM row first. We flip every image on load (stbi_set_flip_vertically_on_load).
// Assimp already gives UVs in OpenGL convention for OBJ/FBX/glTF, so we do NOT
// use aiProcess_FlipUVs in Model.cpp. (Flip in exactly one place, never two.)
// =============================================================================
#pragma once

#include <glad/glad.h>

#include <string>
#include <unordered_map>

namespace TextureCache {

// Load a texture from a FULL path (use Paths::asset(...) to build it).
// Returns the cached texture if this file was loaded before.
// Returns the checker texture (and prints a warning) if the file can't be read.
GLuint load(const std::string& fullPath);

// Load an image that is stored inside a model file (FBX / GLB embedded textures).
//   cacheKey : unique name, e.g. "<modelPath>*0"
//   data/size: compressed image bytes (PNG/JPG...) as stored in the model
GLuint loadFromMemory(const std::string& cacheKey, const unsigned char* data, int sizeBytes);

// Load raw RGBA8 pixels stored inside a model (uncompressed embedded texture).
GLuint loadFromRGBA(const std::string& cacheKey, const unsigned char* rgba, int width, int height);

// The visible "missing texture" checker (created once, on first use).
GLuint checker();

// True if this id is the missing-texture checker.
bool isChecker(GLuint textureId);

// Number of distinct textures currently cached (handy for debugging).
size_t size();

// Delete every cached texture. Call before the OpenGL context is destroyed.
void clear();

} // namespace TextureCache
