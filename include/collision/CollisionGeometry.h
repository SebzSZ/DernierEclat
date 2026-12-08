#pragma once

#include <glm/mat4x4.hpp>

#include "collision/CollisionTypes.h"

enum class ColliderType { AABB, SBB, OBB };

namespace Collision {
    AABB transformBox(const AABB& box, const glm::mat4& matrix);
    SBB transformSphere(const SBB& sphere, const glm::mat4& matrix);
    WorldVolume transformVolume(const GeometryBounds& local, ColliderType type, const glm::mat4& matrix);
}
