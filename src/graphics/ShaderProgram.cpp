#include <fstream>
#include <glm/gtc/type_ptr.hpp>
#include <sstream>
#include <stdexcept>
#include <vector>

#include "graphics/ShaderProgram.h"

// ==============================
// Carga y compilación de una etapa
// ==============================
GLuint ShaderProgram::compile(GLenum stage, const std::filesystem::path& path) {
    std::ifstream file(path);
    if (!file) throw std::runtime_error("[Shader] No se pudo abrir: " + path.u8string());
    std::ostringstream buffer;
    buffer << file.rdbuf();
    const std::string source = buffer.str();
    const char* text = source.c_str();
    const GLuint shader = glCreateShader(stage);
    if (!shader) throw std::runtime_error("[Shader] No se pudo crear: " + path.u8string());
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);
    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        std::vector<char> log(static_cast<std::size_t>(length > 0 ? length : 1), '\0');
        glGetShaderInfoLog(shader, static_cast<GLsizei>(log.size()), nullptr, log.data());
        glDeleteShader(shader);
        throw std::runtime_error("[Shader] Error al compilar " + path.u8string() + ":\n" + log.data());
    }
    return shader;
}

// ==============================
// Enlace del programa
// ==============================
ShaderProgram::ShaderProgram(const std::filesystem::path& vertexFile, const std::filesystem::path& fragmentFile) {
    GLuint vertex = 0;
    GLuint fragment = 0;
    try {
        vertex = compile(GL_VERTEX_SHADER, vertexFile);
        fragment = compile(GL_FRAGMENT_SHADER, fragmentFile);
        program_ = glCreateProgram();
        if (!program_) throw std::runtime_error("[Shader] No se pudo crear el programa.");
        glAttachShader(program_, vertex);
        glAttachShader(program_, fragment);
        glLinkProgram(program_);
        GLint success = GL_FALSE;
        glGetProgramiv(program_, GL_LINK_STATUS, &success);
        if (!success) {
            GLint length = 0;
            glGetProgramiv(program_, GL_INFO_LOG_LENGTH, &length);
            std::vector<char> log(static_cast<std::size_t>(length > 0 ? length : 1), '\0');
            glGetProgramInfoLog(program_, static_cast<GLsizei>(log.size()), nullptr, log.data());
            throw std::runtime_error("[Shader] Error de enlace (" + vertexFile.u8string() + ", "
                                     + fragmentFile.u8string() + "):\n" + log.data());
        }
    } catch (...) {
        if (program_) glDeleteProgram(program_);
        if (vertex) glDeleteShader(vertex);
        if (fragment) glDeleteShader(fragment);
        throw;
    }
    glDetachShader(program_, vertex);
    glDetachShader(program_, fragment);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
}

// ==============================
// Liberación del programa
// ==============================
ShaderProgram::~ShaderProgram() {
    glDeleteProgram(program_);
}

// ==============================
// Uso y envío de parámetros
// ==============================
void ShaderProgram::use() const { glUseProgram(program_); }

GLint ShaderProgram::uniformLocation(const std::string& name) {
    const auto found = uniforms_.find(name);
    if (found != uniforms_.end()) return found->second;
    const GLint location = glGetUniformLocation(program_, name.c_str());
    if (location < 0) throw std::runtime_error("[Shader] Uniform ausente o inactivo: " + name);
    uniforms_.emplace(name, location);
    return location;
}

void ShaderProgram::setMatrix4(const std::string& name, const glm::mat4& value) {
    glUniformMatrix4fv(uniformLocation(name), 1, GL_FALSE, glm::value_ptr(value));
}

void ShaderProgram::setVector3(const std::string& name, const glm::vec3& value) {
    glUniform3fv(uniformLocation(name), 1, glm::value_ptr(value));
}


// ==============================
// Parámetros de materiales y texturas
// ==============================
void ShaderProgram::setVector2(const std::string& name, const glm::vec2& value) {
    glUniform2fv(uniformLocation(name), 1, glm::value_ptr(value));
}
void ShaderProgram::setFloat(const std::string& name, float value) {
    glUniform1f(uniformLocation(name), value);
}
void ShaderProgram::setInt(const std::string& name, int value) {
    glUniform1i(uniformLocation(name), value);
}
