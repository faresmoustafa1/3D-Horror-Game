// =============================================================================
// Shader.h - Loads, compiles and links a vertex + fragment shader program
// from files, and offers simple uniform setters.
//
// Usage:
//   Shader shader(Paths::shader("basic.vert"), Paths::shader("basic.frag"));
//   shader.use();
//   shader.setMat4("uModel", modelMatrix);
// =============================================================================
#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <string>
#include <unordered_map>

class Shader {
public:
    Shader(const std::string& vertexPath, const std::string& fragmentPath);
    ~Shader();

    // A shader owns a GPU program, so it must not be copied.
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    // Make this program the active one.
    void use() const;

    // True if both shaders compiled and the program linked.
    bool isValid() const { return m_program != 0; }
    GLuint id() const { return m_program; }

    // Uniform setters (silently ignore uniforms the shader does not use).
    void setBool(const std::string& name, bool value) const;
    void setInt(const std::string& name, int value) const;
    void setFloat(const std::string& name, float value) const;
    void setVec3(const std::string& name, const glm::vec3& value) const;
    void setVec4(const std::string& name, const glm::vec4& value) const;
    void setMat4(const std::string& name, const glm::mat4& value) const;

private:
    GLint location(const std::string& name) const;

    static std::string readFile(const std::string& path);
    static GLuint compile(GLenum type, const std::string& source, const std::string& path);

    GLuint m_program = 0;
    std::string m_vertexPath;
    std::string m_fragmentPath;

    // Cache: uniform name -> location (glGetUniformLocation is slow-ish).
    mutable std::unordered_map<std::string, GLint> m_locationCache;
};
