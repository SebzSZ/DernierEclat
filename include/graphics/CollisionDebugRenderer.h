#pragma once

#include <filesystem>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <memory>
#include <vector>

#include "graphics/ShaderProgram.h"

class Scene;

class CollisionDebugRenderer {
public:
    CollisionDebugRenderer() = default;
    CollisionDebugRenderer(const CollisionDebugRenderer&) = delete;
    CollisionDebugRenderer& operator=(const CollisionDebugRenderer&) = delete;

    // Crear y destruir mientras el contexto OpenGL del Renderer siga activo.
    void initialize(const std::filesystem::path& assets);
    void render(const Scene& scene, const glm::mat4& view, const glm::mat4& projection);
    bool isEnabled() const { return enabled_; }
    void setEnabled(bool enabled) { enabled_ = enabled; }

private:
    struct Lines {
        Lines() = default;
        Lines(const Lines&) = delete;
        Lines& operator=(const Lines&) = delete;
        ~Lines();
        void upload(const std::vector<glm::vec3>& vertices);
        void swap(Lines& other) noexcept;
        GLuint vao = 0, vbo = 0;
        GLsizei count = 0;
    };

    bool enabled_ = false;
    std::unique_ptr<ShaderProgram> shader_;
    Lines box_, sphere_;
};
