// =============================================================================
// Texture.cpp - stb_image based texture loading + texture cache.
// =============================================================================
#include "graphics/Texture.h"

#include <stb_image.h>

#include <algorithm>
#include <iostream>
#include <vector>

namespace {

std::unordered_map<std::string, GLuint> g_cache; // key -> GL texture id
GLuint g_checker = 0;

// Upload pixels to a new GL texture with repeat wrapping + mipmaps.
GLuint uploadPixels(const unsigned char* pixels, int width, int height, int channels)
{
    GLenum format = GL_RGBA;
    GLint swizzle[4] = { GL_RED, GL_GREEN, GL_BLUE, GL_ALPHA };
    switch (channels) {
    case 1: // grayscale -> show as gray, not red
        format = GL_RED;
        swizzle[0] = GL_RED; swizzle[1] = GL_RED; swizzle[2] = GL_RED; swizzle[3] = GL_ONE;
        break;
    case 2: // grayscale + alpha
        format = GL_RG;
        swizzle[0] = GL_RED; swizzle[1] = GL_RED; swizzle[2] = GL_RED; swizzle[3] = GL_GREEN;
        break;
    case 3:
        format = GL_RGB;
        break;
    default:
        format = GL_RGBA;
        break;
    }

    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);

    // Rows of RGB images are not always 4-byte aligned.
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(format), width, height, 0,
                 format, GL_UNSIGNED_BYTE, pixels);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, swizzle);
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glBindTexture(GL_TEXTURE_2D, 0);
    return tex;
}

} // namespace

namespace TextureCache {

GLuint checker()
{
    if (g_checker != 0) {
        return g_checker;
    }
    // 64x64 pixels, 8x8 squares of magenta and black: impossible to miss.
    const int size = 64;
    const int square = 8;
    std::vector<unsigned char> pixels(size * size * 4);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const bool magenta = ((x / square) + (y / square)) % 2 == 0;
            unsigned char* p = &pixels[(y * size + x) * 4];
            p[0] = magenta ? 255 : 0;
            p[1] = 0;
            p[2] = magenta ? 255 : 0;
            p[3] = 255;
        }
    }
    g_checker = uploadPixels(pixels.data(), size, size, 4);
    // Sharp squares instead of blurry ones.
    glBindTexture(GL_TEXTURE_2D, g_checker);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D, 0);
    return g_checker;
}

bool isChecker(GLuint textureId)
{
    return textureId != 0 && textureId == g_checker;
}

GLuint load(const std::string& fullPath)
{
    auto it = g_cache.find(fullPath);
    if (it != g_cache.end()) {
        return it->second; // already loaded: reuse it
    }

    stbi_set_flip_vertically_on_load(true);
    int width = 0, height = 0, channels = 0;
    unsigned char* pixels = stbi_load(fullPath.c_str(), &width, &height, &channels, 0);
    if (!pixels) {
        std::cerr << "[Texture] WARNING: could not load '" << fullPath << "' ("
                  << stbi_failure_reason() << "). Using the missing-texture checker.\n";
        GLuint fallback = checker();
        g_cache[fullPath] = fallback; // don't retry (and re-warn) every time
        return fallback;
    }

    GLuint tex = uploadPixels(pixels, width, height, channels);
    stbi_image_free(pixels);

    g_cache[fullPath] = tex;
    std::cout << "[Texture] Loaded " << fullPath << " (" << width << "x" << height
              << ", " << channels << " ch)\n";
    return tex;
}

GLuint loadFromMemory(const std::string& cacheKey, const unsigned char* data, int sizeBytes)
{
    auto it = g_cache.find(cacheKey);
    if (it != g_cache.end()) {
        return it->second;
    }

    stbi_set_flip_vertically_on_load(true);
    int width = 0, height = 0, channels = 0;
    unsigned char* pixels = stbi_load_from_memory(data, sizeBytes, &width, &height, &channels, 0);
    if (!pixels) {
        std::cerr << "[Texture] WARNING: could not decode embedded texture '" << cacheKey
                  << "'. Using the missing-texture checker.\n";
        g_cache[cacheKey] = checker();
        return g_cache[cacheKey];
    }

    GLuint tex = uploadPixels(pixels, width, height, channels);
    stbi_image_free(pixels);
    g_cache[cacheKey] = tex;
    std::cout << "[Texture] Loaded embedded " << cacheKey << " (" << width << "x" << height << ")\n";
    return tex;
}

GLuint loadFromRGBA(const std::string& cacheKey, const unsigned char* rgba, int width, int height)
{
    auto it = g_cache.find(cacheKey);
    if (it != g_cache.end()) {
        return it->second;
    }
    // Flip rows ourselves so it matches the stb_image convention above.
    std::vector<unsigned char> flipped(static_cast<size_t>(width) * height * 4);
    for (int y = 0; y < height; ++y) {
        const unsigned char* src = rgba + static_cast<size_t>(height - 1 - y) * width * 4;
        std::copy(src, src + width * 4, flipped.begin() + static_cast<size_t>(y) * width * 4);
    }
    GLuint tex = uploadPixels(flipped.data(), width, height, 4);
    g_cache[cacheKey] = tex;
    return tex;
}

size_t size()
{
    return g_cache.size();
}

void clear()
{
    for (auto& entry : g_cache) {
        if (entry.second != 0 && entry.second != g_checker) {
            glDeleteTextures(1, &entry.second);
        }
    }
    g_cache.clear();
    if (g_checker) {
        glDeleteTextures(1, &g_checker);
        g_checker = 0;
    }
}

} // namespace TextureCache
