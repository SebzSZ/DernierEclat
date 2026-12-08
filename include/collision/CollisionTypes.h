#pragma once

#include <variant>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

// ==============================
// Volumenes geometricos
// ==============================
struct AABB {
    glm::vec3 min{0.0f};
    glm::vec3 max{0.0f};
};

struct SBB {
    glm::vec3 center{0.0f};
    float radius = 0.0f;
};

struct OBB {
    glm::vec3 center{0.0f};
    glm::vec3 halfExtents{0.0f};
    glm::quat orientation{1.0f, 0.0f, 0.0f, 0.0f};
};

using WorldVolume = std::variant<AABB, SBB, OBB>;

struct GeometryBounds {
    AABB box;
    SBB sphere;
};

// ==============================
// Resultado de contacto
// ==============================
enum class ContactState { Separated, Touching, Penetrating };

struct Contact {
    ContactState state = ContactState::Separated;
    glm::vec3 normal{0.0f};
    float depth = 0.0f;
};

namespace Collision {
    inline constexpr float LinearTolerance = 1.0e-4f;
    inline constexpr float AxisTolerance = 1.0e-6f;
}