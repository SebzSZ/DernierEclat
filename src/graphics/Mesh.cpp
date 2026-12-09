#include <algorithm>
#include <cstddef>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>

#include "graphics/Mesh.h"

Mesh::Mesh(MeshData data) {
    if (data.vertices.empty() || data.indices.empty() || data.indices.size() % 3 != 0)
        throw std::invalid_argument("[Mesh] Se requieren vértices e índices de triángulos.");
    if (data.indices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max()))
        throw std::invalid_argument("[Mesh] Demasiados índices para una llamada de dibujo.");
    for (auto index : data.indices)
        if (index >= data.vertices.size())
            throw std::invalid_argument("[Mesh] Índice fuera de los vértices disponibles.");

    hasUV_ = data.hasUV;

    auto minimum = data.vertices[data.indices.front()].position;
    auto maximum = minimum;
    for (auto index : data.indices) {
        minimum = glm::min(minimum, data.vertices[index].position);
        maximum = glm::max(maximum, data.vertices[index].position);
    }
    localCenter_ = minimum + (maximum - minimum) * 0.5f;
    bounds_.box = {minimum, maximum};
    bounds_.sphere.center = localCenter_;
    double radiusSquared = 0.0;
    for (auto index : data.indices) {
        const auto delta = glm::dvec3(data.vertices[index].position) - glm::dvec3(localCenter_);
        radiusSquared = std::max(radiusSquared, glm::dot(delta, delta));
    }
    const double radius = std::sqrt(radiusSquared);
    bounds_.sphere.radius = static_cast<float>(radius);
    if (static_cast<double>(bounds_.sphere.radius) < radius)
        bounds_.sphere.radius = std::nextafter(bounds_.sphere.radius, std::numeric_limits<float>::infinity());

    // Construye tangentes para primitivas y modelos con la misma convención UV.
    std::vector<glm::vec3> tan(data.vertices.size(), glm::vec3(0));
    std::vector<glm::vec3> bitan(data.vertices.size(), glm::vec3(0));
    for (std::size_t i = 0; i < data.indices.size(); i += 3) {
        const auto a = data.indices[i], b = data.indices[i + 1], c = data.indices[i + 2];
        const auto e1 = data.vertices[b].position - data.vertices[a].position;
        const auto e2 = data.vertices[c].position - data.vertices[a].position;
        const auto d1 = data.vertices[b].uv - data.vertices[a].uv;
        const auto d2 = data.vertices[c].uv - data.vertices[a].uv;
        const float det = d1.x * d2.y - d1.y * d2.x;
        if (std::abs(det) < 1e-10f) continue;
        const auto t = (e1 * d2.y - e2 * d1.y) / det;
        const auto bt = (e2 * d1.x - e1 * d2.x) / det;
        for (auto j : {a, b, c}) {
            tan[j] += t;
            bitan[j] += bt;
        }
    }
    for (std::size_t i = 0; i < data.vertices.size(); ++i) {
        auto& v = data.vertices[i];
        const auto n = glm::length(v.normal) > 1e-8f ? glm::normalize(v.normal) : glm::vec3(0, 1, 0);
        auto t = tan[i] - n * glm::dot(n, tan[i]);
        if (glm::length(t) < 1e-8f)
            t = glm::cross(std::abs(n.y) < 0.99f ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0), n);
        t = glm::normalize(t);
        v.tangent = glm::vec4(t, glm::dot(glm::cross(n, t), bitan[i]) < 0 ? -1.0f : 1.0f);
    }
    indexCount_ = static_cast<GLsizei>(data.indices.size());
    const auto vertexBytes = static_cast<GLsizeiptr>(data.vertices.size() * sizeof(Vertex));
    const auto indexBytes = static_cast<GLsizeiptr>(data.indices.size() * sizeof(std::uint32_t));
    try {
        glGenVertexArrays(1, &vao_);
        glBindVertexArray(vao_);
        if (!vao_ || !glIsVertexArray(vao_)) throw std::runtime_error("[Mesh] No se pudo crear el VAO.");

        glGenBuffers(1, &vbo_);
        if (!vbo_)
            throw std::runtime_error("[Mesh] No se pudo crear el VBO de " + std::to_string(vertexBytes) + " bytes.");
        glBindBuffer(GL_ARRAY_BUFFER, vbo_);
        glBufferData(GL_ARRAY_BUFFER, vertexBytes, data.vertices.data(), GL_STATIC_DRAW);
        // Consulta la reserva efectiva, sin atribuirle errores OpenGL anteriores.
        GLint64 allocatedBytes = 0;
        glGetBufferParameteri64v(GL_ARRAY_BUFFER, GL_BUFFER_SIZE, &allocatedBytes);
        if (allocatedBytes != vertexBytes)
            throw std::runtime_error("[Mesh] Fallo al reservar VBO: " + std::to_string(vertexBytes) + " bytes solicitados.");

        glGenBuffers(1, &ebo_);
        if (!ebo_)
            throw std::runtime_error("[Mesh] No se pudo crear el EBO de " + std::to_string(indexBytes) + " bytes.");
        // El binding del EBO queda asociado al VAO para las llamadas de dibujo posteriores.
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indexBytes, data.indices.data(), GL_STATIC_DRAW);
        allocatedBytes = 0;
        glGetBufferParameteri64v(GL_ELEMENT_ARRAY_BUFFER, GL_BUFFER_SIZE, &allocatedBytes);
        if (allocatedBytes != indexBytes)
            throw std::runtime_error("[Mesh] Fallo al reservar EBO: " + std::to_string(indexBytes) + " bytes solicitados.");

        // Contrato con los vertex shaders: 0 = posición, 1 = normal, 2 = UV.
        // offsetof respeta la disposición real de Vertex, incluido cualquier relleno.
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, position)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, normal)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, uv)));
        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, tangent)));
        glEnableVertexAttribArray(4);
        glVertexAttribIPointer(4, 4, GL_INT, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, boneIds)));
        glEnableVertexAttribArray(5);
        glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, boneWeights)));
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    } catch (...) {
        // El destructor no se ejecuta si falla la construcción.
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glDeleteBuffers(1, &ebo_);
        glDeleteBuffers(1, &vbo_);
        glDeleteVertexArrays(1, &vao_);
        throw;
    }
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
