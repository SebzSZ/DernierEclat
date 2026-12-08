#include <algorithm>
#include <cmath>
#include <limits>

#include "collision/CollisionQueries.h"

namespace {
    constexpr double LinearTolerance = Collision::LinearTolerance;
    constexpr double AxisTolerance = Collision::AxisTolerance;

    struct Box {
        glm::dvec3 center;
        glm::dvec3 halfExtents;
        glm::dmat3 axes;
    };

    Box asBox(const AABB& box) {
        const glm::dvec3 minimum(box.min), maximum(box.max);
        return {(minimum + maximum) * 0.5,
                (maximum - minimum) * 0.5, glm::dmat3(1.0)};
    }

    Box asBox(const OBB& box) {
        const auto rotation = glm::normalize(glm::dquat(box.orientation));
        return {glm::dvec3(box.center), glm::dvec3(box.halfExtents),
                glm::mat3_cast(rotation)};
    }

    void setContact(Contact& result, double penetration, const glm::dvec3& normal) {
        result.state = penetration > LinearTolerance ? ContactState::Penetrating : ContactState::Touching;
        result.normal = glm::vec3(normal);
        result.depth = result.state == ContactState::Penetrating ? static_cast<float>(penetration) : 0.0f;
    }

    bool query(const SBB& first, const SBB& second, Contact* result) {
        const glm::dvec3 delta = glm::dvec3(first.center) - glm::dvec3(second.center);
        const double distanceSquared = glm::dot(delta, delta);
        const double radiusSum = static_cast<double>(first.radius) + second.radius;
        const double limit = radiusSum + LinearTolerance;
        if (distanceSquared > limit * limit) return false;
        if (!result) return true;

        const double distance = std::sqrt(distanceSquared);
        const auto normal = distance > 0.0 ? delta / distance : glm::dvec3(1.0, 0.0, 0.0);
        setContact(*result, radiusSum - distance, normal);
        return true;
    }

    bool sphereBox(const SBB& sphere, const Box& box, Contact* result) {
        const auto relativeCenter = glm::dvec3(sphere.center) - box.center;
        const auto localCenter = glm::transpose(box.axes) * relativeCenter;
        // Clamp geometrico del punto mas cercano; no modifica dimensiones.
        const auto closest = glm::clamp(localCenter, -box.halfExtents, box.halfExtents);
        const auto delta = localCenter - closest;
        const double distanceSquared = glm::dot(delta, delta);
        const double radius = sphere.radius;
        const double limit = radius + LinearTolerance;
        if (distanceSquared > limit * limit) return false;
        if (!result) return true;

        if (distanceSquared > 0.0) {
            const double distance = std::sqrt(distanceSquared);
            setContact(*result, radius - distance, box.axes * (delta / distance));
        } else {
            // Centro dentro o en la frontera: salir exige radio + distancia
            // a la cara mas proxima, no radio - distancia al punto cercano.
            int nearestAxis = 0;
            double faceDistance = box.halfExtents[0] - std::abs(localCenter[0]);
            for (int i = 1; i < 3; ++i) {
                const double candidate = box.halfExtents[i] - std::abs(localCenter[i]);
                if (candidate < faceDistance) {
                    faceDistance = candidate;
                    nearestAxis = i;
                }
            }
            const double sign = localCenter[nearestAxis] < 0.0 ? -1.0 : 1.0;
            setContact(*result, radius + faceDistance, sign * box.axes[nearestAxis]);
        }
        return true;
    }

    bool query(const SBB& sphere, const AABB& box, Contact* result) {
        return sphereBox(sphere, asBox(box), result);
    }

    bool query(const SBB& sphere, const OBB& box, Contact* result) {
        return sphereBox(sphere, asBox(box), result);
    }

    bool query(const AABB& box, const SBB& sphere, Contact* result) {
        const bool hit = query(sphere, box, result);
        if (hit && result) result->normal = -result->normal;
        return hit;
    }

    bool query(const OBB& box, const SBB& sphere, Contact* result) {
        const bool hit = query(sphere, box, result);
        if (hit && result) result->normal = -result->normal;
        return hit;
    }

    bool query(const AABB& first, const AABB& second, Contact* result) {
        double bestDepth = std::numeric_limits<double>::infinity();
        glm::dvec3 bestNormal(1.0, 0.0, 0.0);
        for (int i = 0; i < 3; ++i) {
            const double negativeExit = static_cast<double>(first.max[i]) - second.min[i];
            const double positiveExit = static_cast<double>(second.max[i]) - first.min[i];
            const double depth = std::min(negativeExit, positiveExit);
            if (depth < -LinearTolerance) return false;
            if (result && depth < bestDepth) {
                bestDepth = depth;
                bestNormal = glm::dvec3(0.0);
                bestNormal[i] = negativeExit < positiveExit ? -1.0 : 1.0;
            }
        }
        if (result) setContact(*result, bestDepth, bestNormal);
        return true;
    }

    bool boxBox(const Box& a, const Box& b, Contact* result) {
        // R[i][j] = Ai . Bj. Arrays expresan los indices matematicos sin
        // confundirlos con la convencion de columnas de las matrices GLM.
        double rotation[3][3], absoluteRotation[3][3];
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                rotation[i][j] = glm::dot(a.axes[i], b.axes[j]);
                absoluteRotation[i][j] = std::abs(rotation[i][j]);
            }
        }
        const auto displacement = b.center - a.center;
        const glm::dvec3 translation(
            glm::dot(displacement, a.axes[0]),
            glm::dot(displacement, a.axes[1]),
            glm::dot(displacement, a.axes[2]));

        double bestDepth = std::numeric_limits<double>::infinity();
        glm::dvec3 bestNormal(1.0, 0.0, 0.0);
        const auto testAxis = [&](const glm::dvec3& axis, double offset,
                                  double radiusA, double radiusB) {
            const double lengthSquared = glm::dot(axis, axis);
            const double depth = radiusA + radiusB - std::abs(offset);
            // Equivale a depth < -tolerancia * longitud. La forma cuadrada
            // evita raices en la consulta booleana y comparte su criterio.
            if (depth < 0.0 && depth * depth >
                LinearTolerance * LinearTolerance * lengthSquared) return false;
            if (result) {
                const double axisLength = std::sqrt(lengthSquared);
                const double normalizedDepth = depth / axisLength;
                if (normalizedDepth < bestDepth) {
                    bestDepth = normalizedDepth;
                    bestNormal = (offset > 0.0 ? -axis : axis) / axisLength;
                }
            }
            return true;
        };

        // Tres ejes de A.
        for (int i = 0; i < 3; ++i) {
            const double radiusB = b.halfExtents[0] * absoluteRotation[i][0]
                + b.halfExtents[1] * absoluteRotation[i][1]
                + b.halfExtents[2] * absoluteRotation[i][2];
            if (!testAxis(a.axes[i], translation[i], a.halfExtents[i], radiusB))
                return false;
        }
        // Tres ejes de B.
        for (int j = 0; j < 3; ++j) {
            const double radiusA = a.halfExtents[0] * absoluteRotation[0][j]
                + a.halfExtents[1] * absoluteRotation[1][j]
                + a.halfExtents[2] * absoluteRotation[2][j];
            const double offset = translation[0] * rotation[0][j]
                + translation[1] * rotation[1][j]
                + translation[2] * rotation[2][j];
            if (!testAxis(b.axes[j], offset, radiusA, b.halfExtents[j])) return false;
        }
        // Nueve ejes Ai x Bj: mismas proyecciones SAT que el original,
        // agrupadas por indices ciclicos en lugar de nueve bloques copiados.
        for (int i = 0; i < 3; ++i) {
            const int nextI = (i + 1) % 3, lastI = (i + 2) % 3;
            for (int j = 0; j < 3; ++j) {
                const auto axis = glm::cross(a.axes[i], b.axes[j]);
                if (glm::dot(axis, axis) < AxisTolerance * AxisTolerance) continue;
                const int nextJ = (j + 1) % 3, lastJ = (j + 2) % 3;
                const double radiusA = a.halfExtents[nextI] * absoluteRotation[lastI][j]
                    + a.halfExtents[lastI] * absoluteRotation[nextI][j];
                const double radiusB = b.halfExtents[nextJ] * absoluteRotation[i][lastJ]
                    + b.halfExtents[lastJ] * absoluteRotation[i][nextJ];
                const double offset = translation[lastI] * rotation[nextI][j]
                    - translation[nextI] * rotation[lastI][j];
                if (!testAxis(axis, offset, radiusA, radiusB)) return false;
            }
        }
        if (result) setContact(*result, bestDepth, bestNormal);
        return true;
    }

    bool query(const AABB& first, const OBB& second, Contact* result) {
        return boxBox(asBox(first), asBox(second), result);
    }

    bool query(const OBB& first, const AABB& second, Contact* result) {
        const bool hit = query(second, first, result);
        if (hit && result) result->normal = -result->normal;
        return hit;
    }

    bool query(const OBB& first, const OBB& second, Contact* result) {
        return boxBox(asBox(first), asBox(second), result);
    }
}

namespace Collision {
    bool intersects(const WorldVolume& first, const WorldVolume& second) {
        return std::visit([](const auto& a, const auto& b) {
            return query(a, b, nullptr);
        }, first, second);
    }

    Contact contact(const WorldVolume& first, const WorldVolume& second) {
        Contact result;
        std::visit([&](const auto& a, const auto& b) {
            return query(a, b, &result);
        }, first, second);
        return result;
    }
}
