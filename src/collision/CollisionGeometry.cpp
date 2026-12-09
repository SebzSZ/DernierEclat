#include <algorithm>
#include <cmath>
#include <limits>

#include <glm/gtc/quaternion.hpp>

#include "collision/CollisionGeometry.h"
#include "collision/CollisionQueries.h"

namespace {
    float upper(double value) {
        const float result = static_cast<float>(value);
        return static_cast<double>(result) < value
                   ? std::nextafter(result, std::numeric_limits<float>::infinity())
                   : result;
    }

    float lower(double value) {
        const float result = static_cast<float>(value);
        return static_cast<double>(result) > value
                   ? std::nextafter(result, -std::numeric_limits<float>::infinity())
                   : result;
    }

    glm::dvec3 center(const AABB& box) {
        return (glm::dvec3(box.min) + glm::dvec3(box.max)) * 0.5;
    }

    glm::dvec3 extent(const AABB& box) {
        return (glm::dvec3(box.max) - glm::dvec3(box.min)) * 0.5;
    }

    bool orthogonal(const glm::dmat3& basis) {
        for (int i = 0; i < 3; ++i) {
            if (glm::dot(basis[i], basis[i]) == 0.0) return false;
            for (int j = i + 1; j < 3; ++j)
                if (std::abs(glm::dot(basis[i], basis[j])) >
                    Collision::AxisTolerance * glm::length(basis[i]) * glm::length(basis[j]))
                    return false;
        }
        return true;
    }

    OBB identityBox(const AABB& box) {
        const auto exactCenter = center(box);
        OBB result;
        result.center = glm::vec3(exactCenter);
        const auto half = extent(box) + glm::abs(exactCenter - glm::dvec3(result.center));
        for (int i = 0; i < 3; ++i) result.halfExtents[i] = upper(half[i]);
        return result;
    }
}

AABB Collision::transformBox(const AABB& box, const glm::mat4& matrix) {
    const glm::dmat3 basis(matrix);
    const glm::dvec3 c = basis * center(box) + glm::dvec3(matrix[3]);
    const auto e = extent(box);
    const auto half = glm::abs(basis[0]) * e.x + glm::abs(basis[1]) * e.y + glm::abs(basis[2]) * e.z;
    AABB result;
    for (int i = 0; i < 3; ++i) {
        result.min[i] = lower(c[i] - half[i]);
        result.max[i] = upper(c[i] + half[i]);
    }
    return result;
}

SBB Collision::transformSphere(const SBB& sphere, const glm::mat4& matrix) {
    const glm::dmat3 basis(matrix);
    const auto exactCenter = basis * glm::dvec3(sphere.center) + glm::dvec3(matrix[3]);
    double scaleSquared = 0.0;
    if (orthogonal(basis)) {
        for (int i = 0; i < 3; ++i) {
            double row = 0.0;
            for (int j = 0; j < 3; ++j) row += std::abs(glm::dot(basis[i], basis[j]));
            scaleSquared = std::max(scaleSquared, row);
        }
    } else {
        for (int i = 0; i < 3; ++i) scaleSquared += glm::dot(basis[i], basis[i]);
    }
    SBB result;
    result.center = glm::vec3(exactCenter);
    result.radius = upper(static_cast<double>(sphere.radius) * std::sqrt(scaleSquared) +
                          glm::length(exactCenter - glm::dvec3(result.center)));
    return result;
}

WorldVolume Collision::transformVolume(const GeometryBounds& local, ColliderType type,
                                       const glm::mat4& matrix) {
    if (type == ColliderType::AABB) return transformBox(local.box, matrix);
    if (type == ColliderType::SBB) return transformSphere(local.sphere, matrix);

    const glm::dmat3 basis(matrix);
    if (!orthogonal(basis)) return identityBox(transformBox(local.box, matrix));

    glm::dmat3 axes;
    for (int i = 0; i < 3; ++i) axes[i] = glm::normalize(basis[i]);
    if (glm::determinant(axes) < 0.0) axes[0] = -axes[0];

    OBB result;
    result.orientation = glm::normalize(glm::quat_cast(glm::mat3(axes)));
    const glm::dmat3 storedAxes = glm::mat3_cast(glm::normalize(glm::dquat(result.orientation)));
    const auto exactCenter = basis * center(local.box) + glm::dvec3(matrix[3]);
    result.center = glm::vec3(exactCenter);
    const auto half = extent(local.box);
    for (int i = 0; i < 3; ++i) {
        double projected = std::abs(glm::dot(storedAxes[i], exactCenter - glm::dvec3(result.center)));
        for (int j = 0; j < 3; ++j) projected += std::abs(glm::dot(storedAxes[i], basis[j])) * half[j];
        result.halfExtents[i] = upper(projected);
    }
    return result;
}
