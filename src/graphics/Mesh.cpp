#include <cstddef>
#include <limits>
#include <stdexcept>

#include "graphics/Mesh.h"

// ==============================
// Gestión de geometría en GPU
// ==============================
Mesh::Mesh(const MeshData& data) {
    if (data.vertices.empty() || data.indices.empty() || data.indices.size() % 3 != 0)
        throw std::invalid_argument("[Mesh] Se requieren vértices e índices de triángulos.");
    if (data.indices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max()))
        throw std::invalid_argument("[Mesh] Demasiados índices para una llamada de dibujo.");
    for (auto index : data.indices)
        if (index >= data.vertices.size())
            throw std::invalid_argument("[Mesh] Índice fuera de los vértices disponibles.");

    indexCount_ = static_cast<GLsizei>(data.indices.size());
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glGenBuffers(1, &ebo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(data.vertices.size() * sizeof(Vertex)), data.vertices.data(), GL_STATIC_DRAW);
    // El binding del EBO queda asociado al VAO para las llamadas de dibujo posteriores.
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(data.indices.size() * sizeof(std::uint32_t)), data.indices.data(), GL_STATIC_DRAW);

    // Contrato con los vertex shaders: 0 = posición, 1 = normal, 2 = UV.
    // offsetof respeta la disposición real de Vertex, incluido cualquier relleno.
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, normal)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, uv)));
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

Mesh::~Mesh() {
    glDeleteBuffers(1, &ebo_);
    glDeleteBuffers(1, &vbo_);
    glDeleteVertexArrays(1, &vao_);
}

void Mesh::draw() const {
    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}