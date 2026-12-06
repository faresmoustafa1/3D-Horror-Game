// =============================================================================
// Shader.cpp - Shader program loading with clear error messages.
// =============================================================================
#include "graphics/Shader.h"

#include <glm/gtc/type_ptr.hpp>

#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

Shader::Shader(const std::string& vertexPath, const std::string& fragmentPath)
    : m_vertexPath(vertexPath), m_fragmentPath(fragmentPath)
{
    const std::string vertexSource = readFile(vertexPath);
    const std::string fragmentSource = readFile(fragmentPath);
    if (vertexSource.empty() || fragmentSource.empty()) {
        return; // readFile already printed the error
    }

    GLuint vs = compile(GL_VERTEX_SHADER, vertexSource, vertexPath);
    GLuint fs = compile(GL_FRAGMENT_SHADER, fragmentSource, fragmentPath);
    if (vs == 0 || fs == 0) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        return;
    }

    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);

    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked) {
        GLint logLength = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
        std::vector<char> log(static_cast<size_t>(logLength > 1 ? logLength : 1));
        glGetProgramInfoLog(program, logLength, nullptr, log.data());
        std::cerr << "[Shader] LINK ERROR (" << vertexPath << " + " << fragmentPath << "):\n"
                  << log.data() << "\n";
        glDeleteProgram(program);
        program = 0;
    }

    // Shaders are copied into the program; the separate objects are no longer needed.
    glDeleteShader(vs);
    glDeleteShader(fs);

    m_program = program;
    if (m_program) {
        std::cout << "[Shader] Loaded " << vertexPath << " + " << fragmentPath << "\n";
    }
}

Shader::~Shader()
{
    if (m_program) {
        glDeleteProgram(m_program);
    }
}

void Shader::use() const
{
    glUseProgram(m_program);
}

std::string Shader::readFile(const std::string& path)
{
    std::ifstream file(path, std::ios::in | std::ios::binary);
    if (!file) {
        std::cerr << "[Shader] ERROR: cannot open shader file '" << path << "'\n";
        return {};
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

GLuint Shader::compile(GLenum type, const std::string& source, const std::string& path)
{
    GLuint shader = glCreateShader(type);
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        GLint logLength = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
        std::vector<char> log(static_cast<size_t>(logLength > 1 ? logLength : 1));
        glGetShaderInfoLog(shader, logLength, nullptr, log.data());
        const char* kind = (type == GL_VERTEX_SHADER) ? "VERTEX" : "FRAGMENT";
        std::cerr << "[Shader] " << kind << " COMPILE ERROR in '" << path << "':\n"
                  << log.data() << "\n";
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

GLint Shader::location(const std::string& name) const
{
    auto it = m_locationCache.find(name);
    if (it != m_locationCache.end()) {
        return it->second;
    }
    // -1 means "not used by the shader"; glUniform* calls with -1 are ignored.
    GLint loc = m_program ? glGetUniformLocation(m_program, name.c_str()) : -1;
    m_locationCache[name] = loc;
    return loc;
}

void Shader::setBool(const std::string& name, bool value) const
{
    glUniform1i(location(name), value ? 1 : 0);
}

void Shader::setInt(const std::string& name, int value) const
{
    glUniform1i(location(name), value);
}

void Shader::setFloat(const std::string& name, float value) const
{
    glUniform1f(location(name), value);
}

void Shader::setVec3(const std::string& name, const glm::vec3& value) const
{
    glUniform3fv(location(name), 1, glm::value_ptr(value));
}

void Shader::setVec4(const std::string& name, const glm::vec4& value) const
{
    glUniform4fv(location(name), 1, glm::value_ptr(value));
}

void Shader::setMat4(const std::string& name, const glm::mat4& value) const
{
    glUniformMatrix4fv(location(name), 1, GL_FALSE, glm::value_ptr(value));
}
