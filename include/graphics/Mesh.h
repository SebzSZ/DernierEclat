#pragma once

#include <cstdint>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>

#include "collision/CollisionTypes.h"

// ==============================
// Geometría en CPU
// ==============================
struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 uv;
    glm::vec4 tangent{1,0,0,1};
    glm::ivec4 boneIds{0};
    glm::vec4 boneWeights{0};
};

struct MeshData {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    bool hasUV = true;
};

class Mesh {
public:
    // ==============================
    // Creación y liberación de buffers
    // ==============================
    // Sube los datos a GPU; no conserva una referencia al MeshData recibido.
    explicit Mesh(MeshData data);
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    ~Mesh();

    // ==============================
    // Dibujo de geometría
    // ==============================
    void draw() const;
    GLsizei indexCount() const { return indexCount_; }
    bool hasUV() const { return hasUV_; }
    // Centro del AABB de la geometría original, sin deformación por skinning.
    // Sirve para ordenar transparencias aproximadamente, no como bounds animados.
    const glm::vec3& localCenter() const { return localCenter_; }
    const GeometryBounds& localBounds() const { return bounds_; }

private:
    // ==============================
    // Recursos de GPU
    // ==============================
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint ebo_ = 0;
    GLsizei indexCount_ = 0;
    bool hasUV_ = true;
    glm::vec3 localCenter_{0.0f};
    GeometryBounds bounds_{};
};
