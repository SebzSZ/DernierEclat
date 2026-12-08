#include <fstream>
#include <glm/gtc/type_ptr.hpp>
#include <sstream>
#include <stdexcept>
#include <vector>

#include "graphics/LightingSettings.h"
#include "graphics/Model.h"
#include "graphics/ShaderProgram.h"

namespace {
    std::vector<char> shaderInfoLog(GLuint shader) {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);

        std::vector<char> log(
            static_cast<std::size_t>(length > 0 ? length : 1),
            '\0');
        glGetShaderInfoLog(
            shader,
            static_cast<GLsizei>(log.size()),
            nullptr,
            log.data());
        return log;
    }

    std::vector<char> programInfoLog(GLuint program) {
        GLint length = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);

        std::vector<char> log(
            static_cast<std::size_t>(length > 0 ? length : 1),
            '\0');
        glGetProgramInfoLog(
            program,
            static_cast<GLsizei>(log.size()),
            nullptr,
            log.data());
        return log;
    }
}

// ==============================
// Construcción y liberación del programa
// ==============================
GLuint ShaderProgram::compile(GLenum stage, const std::filesystem::path& path, ShaderVariant variant) {
    std::ifstream file(path);
    if (!file) throw std::runtime_error("[Shader] No se pudo abrir: " + path.u8string());
    std::ostringstream buffer;
    buffer << file.rdbuf();
    std::string source = buffer.str();
    const auto versionEnd = source.find('\n');
    if (versionEnd == std::string::npos)
        throw std::runtime_error("[Shader] Falta la directiva #version.");

    const std::string defines =
        "#define MAX_DIRECTIONAL_LIGHTS " +
        std::to_string(LightingSettings::MaxDirectionalLights) + "\n" +
        "#define MAX_POINT_LIGHTS " +
        std::to_string(LightingSettings::MaxPointLights) + "\n" +
        "#define MAX_SPOT_LIGHTS " +
        std::to_string(LightingSettings::MaxSpotLights) + "\n" +
        "#define MAX_SKIN_BONES " +
        std::to_string(MaxSkinBones) + "\n";

    std::string preamble = defines;
    if (variant == ShaderVariant::Terrain) {
        preamble += "#define TERRAIN_SURFACE 1\n";
        if (stage == GL_FRAGMENT_SHADER) {
            const auto shared = path.parent_path() / "terrain_surface.glsl";
            std::ifstream surface(shared);
            if (!surface) throw std::runtime_error("[Shader] No se pudo abrir: " + shared.u8string());
            std::ostringstream text;
            text << surface.rdbuf();
            preamble += text.str() + "\n";
        }
    }
    source.insert(versionEnd + 1, preamble);
    const char* text = source.c_str();
    const GLuint shader = glCreateShader(stage);
    if (!shader) throw std::runtime_error("[Shader] No se pudo crear: " + path.u8string());
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);
    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        const auto log = shaderInfoLog(shader);
        glDeleteShader(shader);
        throw std::runtime_error(
            "[Shader] Error al compilar " + path.u8string() + ":\n" + log.data());
    }
    return shader;
}

ShaderProgram::ShaderProgram(const std::filesystem::path& vertexFile, const std::filesystem::path& fragmentFile, ShaderVariant variant)
    : variant_(variant) {
    GLuint vertex = 0;
    GLuint fragment = 0;
    try {
        vertex = compile(GL_VERTEX_SHADER, vertexFile, variant);
        fragment = compile(GL_FRAGMENT_SHADER, fragmentFile, variant);
        program_ = glCreateProgram();
        if (!program_) throw std::runtime_error("[Shader] No se pudo crear el programa.");
        glAttachShader(program_, vertex);
        glAttachShader(program_, fragment);
        glLinkProgram(program_);
        GLint success = GL_FALSE;
        glGetProgramiv(program_, GL_LINK_STATUS, &success);
        if (!success) {
            const auto log = programInfoLog(program_);
            throw std::runtime_error(
                "[Shader] Error de enlace (" + vertexFile.u8string() + ", "
                + fragmentFile.u8string() + "):\n" + log.data());
        }
    } catch (...) {
        // Si la construcción falla, el destructor de ShaderProgram no se ejecuta.
        // Libera los recursos creados parcialmente antes de propagar el error.
        if (program_) glDeleteProgram(program_);
        if (vertex) glDeleteShader(vertex);
        if (fragment) glDeleteShader(fragment);
        throw;
    }
    // El programa enlazado conserva su ejecutable; ya no necesita mantener
    // los objetos de las etapas vertex y fragment.
    glDetachShader(program_, vertex);
    glDetachShader(program_, fragment);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
}

ShaderProgram::~ShaderProgram() {
    if (bonesBuffer_) glDeleteBuffers(1,&bonesBuffer_);
    glDeleteProgram(program_);
}

// ==============================
// Activación y actualización de uniforms
// ==============================
void ShaderProgram::use() const { glUseProgram(program_); }

GLint ShaderProgram::uniformLocation(const std::string& name) {
    const auto found = uniforms_.find(name);
    if (found != uniforms_.end()) {
        return found->second;
    }

    // También conserva -1: los uniforms ausentes o eliminados por el compilador
    // no necesitan volver a consultarse en cada dibujo.
    const GLint location = glGetUniformLocation(program_, name.c_str());
    uniforms_.emplace(name, location);
    return location;
}

void ShaderProgram::setMatrix4(const std::string& name, const glm::mat4& value) {
    const GLint location = uniformLocation(name);
    if (location >= 0) glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(value));
}

void ShaderProgram::setVector3(const std::string& name, const glm::vec3& value) {
    const GLint location = uniformLocation(name);
    if (location >= 0) glUniform3fv(location, 1, glm::value_ptr(value));
}

void ShaderProgram::setVector2(const std::string& name, const glm::vec2& value) {
    const GLint location = uniformLocation(name);
    if (location >= 0) glUniform2fv(location, 1, glm::value_ptr(value));
}

void ShaderProgram::setFloat(const std::string& name, float value) {
    const GLint location = uniformLocation(name);
    if (location >= 0) glUniform1f(location, value);
}

void ShaderProgram::setInt(const std::string& name, int value) {
    const GLint location = uniformLocation(name);
    if (location >= 0) glUniform1i(location, value);
}

void ShaderProgram::setBones(const std::vector<glm::mat4>& matrices) {
    if (matrices.size() > MaxSkinBones) {
        throw std::runtime_error(
            "[Shader] Limite de " + std::to_string(MaxSkinBones) + " huesos.");
    }

    if (!bonesBuffer_) {
        const auto block = glGetUniformBlockIndex(program_, "SkinPalette");
        if (block == GL_INVALID_INDEX) {
            throw std::runtime_error("[Shader] El shader no admite SkinPalette.");
        }

        GLint limit = 0;
        glGetIntegerv(GL_MAX_UNIFORM_BLOCK_SIZE, &limit);

        const GLsizeiptr paletteBytes =
            static_cast<GLsizeiptr>(MaxSkinBones) *
            static_cast<GLsizeiptr>(sizeof(glm::mat4));
        if (limit < paletteBytes) {
            throw std::runtime_error("[Shader] Bloque de huesos no soportado.");
        }

        glGenBuffers(1, &bonesBuffer_);
        if (!bonesBuffer_) {
            throw std::runtime_error(
                "[Shader] No se pudo crear SkinPalette del programa " + std::to_string(program_) +
                ": " + std::to_string(paletteBytes) + " bytes solicitados.");
        }
        glBindBuffer(GL_UNIFORM_BUFFER, bonesBuffer_);
        glBufferData(GL_UNIFORM_BUFFER, paletteBytes, nullptr, GL_STREAM_DRAW);
        // Solo durante la creación: verifica la reserva sin consumir errores previos.
        GLint64 allocatedBytes = 0;
        glGetBufferParameteri64v(GL_UNIFORM_BUFFER, GL_BUFFER_SIZE, &allocatedBytes);
        if (allocatedBytes != paletteBytes) {
            glBindBuffer(GL_UNIFORM_BUFFER, 0);
            glDeleteBuffers(1, &bonesBuffer_);
            bonesBuffer_ = 0;
            throw std::runtime_error(
                "[Shader] Fallo al reservar SkinPalette del programa " + std::to_string(program_) +
                ": " + std::to_string(paletteBytes) + " bytes solicitados.");
        }
        glUniformBlockBinding(program_, block, 0);
    }

    glBindBuffer(GL_UNIFORM_BUFFER, bonesBuffer_);
    if (!matrices.empty()) {
        const auto bytes = static_cast<GLsizeiptr>(
            matrices.size() * sizeof(glm::mat4));
        glBufferSubData(GL_UNIFORM_BUFFER, 0, bytes, matrices.data());
    }

    glBindBufferBase(GL_UNIFORM_BUFFER, 0, bonesBuffer_);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
}
