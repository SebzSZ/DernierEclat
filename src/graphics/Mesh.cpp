#include <cstddef>
#include <cmath>
#include <limits>
#include <stdexcept>

#include "graphics/Mesh.h"

// ==============================
// Gestión de geometría en GPU
// ==============================
Mesh::Mesh(const MeshData& source) {
    MeshData data = source;
    if (data.vertices.empty() || data.indices.empty() || data.indices.size() % 3 != 0)
        throw std::invalid_argument("[Mesh] Se requieren vértices e índices de triángulos.");
    if (data.indices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max()))
        throw std::invalid_argument("[Mesh] Demasiados índices para una llamada de dibujo.");
    for (auto index : data.indices)
        if (index >= data.vertices.size())
            throw std::invalid_argument("[Mesh] Índice fuera de los vértices disponibles.");

    // Construye tangentes para primitivas y modelos con la misma convención UV.
    std::vector<glm::vec3> tan(data.vertices.size(),glm::vec3(0));
    std::vector<glm::vec3> bitan(data.vertices.size(),glm::vec3(0));
    for (std::size_t i=0; i<data.indices.size(); i+=3) {
        const auto a=data.indices[i], b=data.indices[i+1], c=data.indices[i+2];
        const auto e1=data.vertices[b].position-data.vertices[a].position;
        const auto e2=data.vertices[c].position-data.vertices[a].position;
        const auto d1=data.vertices[b].uv-data.vertices[a].uv;
        const auto d2=data.vertices[c].uv-data.vertices[a].uv;
        const float det=d1.x*d2.y-d1.y*d2.x;
        if (std::abs(det)<1e-10f) continue;
        const auto t=(e1*d2.y-e2*d1.y)/det;
        const auto bt=(e2*d1.x-e1*d2.x)/det;
        for (auto j : {a,b,c}) { tan[j]+=t; bitan[j]+=bt; }
    }
    for (std::size_t i=0; i<data.vertices.size(); ++i) {
        auto& v=data.vertices[i];
        const auto n=glm::length(v.normal)>1e-8f ? glm::normalize(v.normal) : glm::vec3(0,1,0);
        auto t=tan[i]-n*glm::dot(n,tan[i]);
        if (glm::length(t)<1e-8f)
            t=glm::cross(std::abs(n.y)<0.99f ? glm::vec3(0,1,0) : glm::vec3(1,0,0),n);
        t=glm::normalize(t);
        v.tangent=glm::vec4(t,glm::dot(glm::cross(n,t),bitan[i])<0 ? -1.0f : 1.0f);
    }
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
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3,4,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,tangent)));
    glEnableVertexAttribArray(4);
    glVertexAttribIPointer(4,4,GL_INT,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,boneIds)));
    glEnableVertexAttribArray(5);
    glVertexAttribPointer(5,4,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,boneWeights)));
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