#pragma once

#include <filesystem>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include <unordered_map>

enum class ShaderVariant { Standard, Terrain };

class ShaderProgram {
public:
    // ==============================
    // Compilación y liberación
    // ==============================
    ShaderProgram(const std::filesystem::path& vertexFile, const std::filesystem::path& fragmentFile, ShaderVariant variant = ShaderVariant::Standard);
    ShaderProgram(const ShaderProgram&) = delete;
    ShaderProgram& operator=(const ShaderProgram&) = delete;
    ~ShaderProgram();

    // ==============================
    // Uso y parámetros del programa
    // ==============================
    void use() const;
    ShaderVariant variant() const { return variant_; }
    // Requieren activar previamente este programa con use().
    // Los uniforms sin ubicación válida se ignoran.
    void setMatrix4(const std::string& name, const glm::mat4& value);
    void setVector3(const std::string& name, const glm::vec3& value);

    void setVector2(const std::string& name, const glm::vec2& value);
    void setFloat(const std::string& name, float value);
    void setBones(const std::vector<glm::mat4>& matrices);
    void setInt(const std::string& name, int value);

private:
    // ==============================
    // Estado y carga de shaders
    // ==============================
    ShaderVariant variant_ = ShaderVariant::Standard;
    GLuint program_ = 0;
    GLuint bonesBuffer_ = 0;
    std::unordered_map<std::string, GLint> uniforms_;
    GLint uniformLocation(const std::string& name);
    static GLuint compile(GLenum stage, const std::filesystem::path& path, ShaderVariant variant);
};