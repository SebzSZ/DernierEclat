#pragma once

#include <array>
#include <filesystem>
#include <glad/glad.h>
#include <glm/glm.hpp>

// Recurso propio de Scene. Crear y destruir con contexto OpenGL vigente.
class Skybox {
public:
    // Orden OpenGL: +X, -X, +Y, -Y, +Z, -Z. Sin invertir filas.
    using Faces = std::array<std::filesystem::path, 6>;
    explicit Skybox(const Faces& faces);
    Skybox(const Skybox&) = delete;
    Skybox& operator=(const Skybox&) = delete;
    ~Skybox();

    bool enabled = true;
    glm::vec3 rotation{0.0f}; // grados XYZ, misma convención que Transform
    glm::vec3 color{1.0f};    // tinte sRGB, como Material
    float intensity = 1.0f;   // multiplicador lineal, >= 0

    void bind(unsigned unit) const;

private:
    GLuint texture_ = 0;
};
