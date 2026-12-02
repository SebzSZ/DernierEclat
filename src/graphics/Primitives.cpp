#include <cmath>
#include <glm/gtc/constants.hpp>
#include <stdexcept>

#include "graphics/Primitives.h"

namespace {
    // ==============================
    // Construcción de una cara cuadrada
    // ==============================
    void addFace(MeshData& data, glm::vec3 center, glm::vec3 right, glm::vec3 up, glm::vec3 normal) {
        const auto first = static_cast<std::uint32_t>(data.vertices.size());
        data.vertices.push_back({center - right * 0.5f - up * 0.5f, normal, {0, 0}});
        data.vertices.push_back({center + right * 0.5f - up * 0.5f, normal, {1, 0}});
        data.vertices.push_back({center + right * 0.5f + up * 0.5f, normal, {1, 1}});
        data.vertices.push_back({center - right * 0.5f + up * 0.5f, normal, {0, 1}});
        data.indices.insert(data.indices.end(), {first, first + 1, first + 2, first, first + 2, first + 3});
    }

    // ==============================
    // Cubo centrado de lado uno
    // ==============================
    MeshData cube() {
        MeshData data;
        addFace(data, {0, 0, 0.5f}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1});
        addFace(data, {0, 0, -0.5f}, {-1, 0, 0}, {0, 1, 0}, {0, 0, -1});
        addFace(data, {0.5f, 0, 0}, {0, 0, -1}, {0, 1, 0}, {1, 0, 0});
        addFace(data, {-0.5f, 0, 0}, {0, 0, 1}, {0, 1, 0}, {-1, 0, 0});
        addFace(data, {0, 0.5f, 0}, {1, 0, 0}, {0, 0, -1}, {0, 1, 0});
        addFace(data, {0, -0.5f, 0}, {1, 0, 0}, {0, 0, 1}, {0, -1, 0});
        return data;
    }

    // ==============================
    // Esfera de diámetro uno
    // ==============================
    MeshData sphere(unsigned slices, unsigned stacks) {
        if (slices < 3 || stacks < 2)
            throw std::invalid_argument("[Primitives] Esfera: fragmentos muy pequeños.");

        MeshData data;
        for (unsigned i = 0; i <= stacks; ++i) {
            const float v = static_cast<float>(i) / stacks;
            const float theta = v * glm::pi<float>();
            for (unsigned j = 0; j <= slices; ++j) {
                const float u = static_cast<float>(j) / slices;
                const float phi = u * glm::two_pi<float>();
                const glm::vec3 normal(std::sin(theta) * std::cos(phi), std::cos(theta), std::sin(theta) * std::sin(phi));
                data.vertices.push_back({normal * 0.5f, normal, {u, 1.0f - v}});
            }
        }
        for (unsigned i = 0; i < stacks; ++i) {
            for (unsigned j = 0; j < slices; ++j) {
                const auto a = i * (slices + 1) + j;
                const auto b = a + slices + 1;

                // Omitir el triángulo degenerado de cada polo.
                if (i != 0) data.indices.insert(data.indices.end(), {a, a + 1, b});
                if (i != stacks - 1) data.indices.insert(data.indices.end(), {a + 1, b + 1, b});
            }
        }
        return data;
    }
}

// ==============================
// Selección del generador
// ==============================
MeshData Primitives::create(PrimitiveType type, unsigned slices, unsigned stacks) {
    switch (type) {
    case PrimitiveType::Cube: return cube();
    case PrimitiveType::Sphere: return sphere(slices, stacks);
    case PrimitiveType::Plane: {
        MeshData data;
        addFace(data, {0, 0, 0}, {1, 0, 0}, {0, 0, -1}, {0, 1, 0});
        return data;
    }
    }
    throw std::invalid_argument("[Primitives] Tipo desconocido");
}