#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <stdexcept>

#include "components/Collider.h"
#include "components/MeshRenderer.h"
#include "scene/GameObject.h"

namespace {
    bool finite(const glm::vec3& value) {
        return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
    }

    float upper(double value) {
        const float result = static_cast<float>(value);
        return static_cast<double>(result) < value
            ? std::nextafter(result, std::numeric_limits<float>::infinity()) : result;
    }

    void validate(const glm::vec3& center, const glm::vec3& half) {
        if (!finite(center) || !finite(half) || half.x < 0 || half.y < 0 || half.z < 0)
            throw std::invalid_argument("[Collider] Centro finito y dimensiones finitas no negativas requeridos.");
    }

    AABB centeredBox(const glm::vec3& center, const glm::vec3& half) {
        // Reutiliza el redondeo exterior de la transformación de cajas.
        glm::mat4 translation(1.0f);
        translation[3] = glm::vec4(center, 1.0f);
        return Collision::transformBox(AABB{-half, half}, translation);
    }
}

Collider::Collider(ColliderType type, GeometryScope scope) : type_(type), scope_(scope) {}

void Collider::setAutomatic(ColliderType type, GeometryScope scope) {
    type_ = type;
    scope_ = scope;
    mode_ = ColliderMode::Automatic;
    prepared_ = false;
    sources_.clear();
}

void Collider::setManualBox(ColliderType type, const glm::vec3& center, const glm::vec3& half) {
    validate(center, half);
    const GeometryBounds next{centeredBox(center, half), SBB{center, upper(glm::length(glm::dvec3(half)))}};
    type_ = type;
    mode_ = ColliderMode::Manual;
    bounds_ = next;
    prepared_ = true;
    sources_.clear();
}

void Collider::setManualAABB(const glm::vec3& center, const glm::vec3& half) {
    setManualBox(ColliderType::AABB, center, half);
}

void Collider::setManualOBB(const glm::vec3& center, const glm::vec3& half) {
    setManualBox(ColliderType::OBB, center, half);
}

void Collider::setManualSBB(const glm::vec3& center, float radius) {
    validate(center, glm::vec3(radius));
    const GeometryBounds next{centeredBox(center, glm::vec3(radius)), SBB{center, radius}};
    type_ = ColliderType::SBB;
    mode_ = ColliderMode::Manual;
    bounds_ = next;
    prepared_ = true;
    sources_.clear();
}

void Collider::rebuild() {
    if (mode_ == ColliderMode::Automatic) prepared_ = false;
}

std::vector<Collider::Contribution> Collider::collect(GeometryScope scope) const {
    std::vector<Contribution> result;
    auto& owner = object();
    std::function<void(GameObject&, const glm::mat4&)> visit;
    visit = [&](GameObject& current, const glm::mat4& relative) {
        if (current.isPendingDestroy()) return;
        if (&current != &owner && current.getComponent<Collider>()) return;
        if (const auto* renderer = current.getComponent<MeshRenderer>())
            result.push_back({current.id(), renderer->geometryBounds(), relative});
        if (scope == GeometryScope::Subtree)
            for (auto* child : current.children())
                visit(*child, relative * child->geometryLocalMatrix());
    };
    visit(owner, glm::mat4(1.0f));
    return result;
}

bool Collider::equal(const Contribution& a, const Contribution& b) {
    return a.objectId == b.objectId && a.relative == b.relative &&
           a.bounds.box.min == b.bounds.box.min && a.bounds.box.max == b.bounds.box.max &&
           a.bounds.sphere.center == b.bounds.sphere.center && a.bounds.sphere.radius == b.bounds.sphere.radius;
}

GeometryBounds Collider::aggregate(const std::vector<Contribution>& sources) const {
    if (sources.empty())
        throw std::runtime_error("[Collider] Sin geometria automatica en '" + object().name() + "'. Use Subtree, revise los cortes o configure Manual.");
    GeometryBounds result;
    result.box = Collision::transformBox(sources.front().bounds.box, sources.front().relative);
    std::vector<SBB> spheres;
    spheres.reserve(sources.size());
    for (const auto& source : sources) {
        const auto box = Collision::transformBox(source.bounds.box, source.relative);
        result.box.min = glm::min(result.box.min, box.min);
        result.box.max = glm::max(result.box.max, box.max);
        spheres.push_back(Collision::transformSphere(source.bounds.sphere, source.relative));
    }
    result.sphere.center = glm::vec3((glm::dvec3(result.box.min) + glm::dvec3(result.box.max)) * 0.5);
    double radius = 0.0;
    for (const auto& sphere : spheres)
        radius = std::max(radius, glm::length(glm::dvec3(sphere.center) -
                                            glm::dvec3(result.sphere.center)) + sphere.radius);
    result.sphere.radius = upper(radius);
    return result;
}

void Collider::prepare() const {
    if (mode_ == ColliderMode::Manual) return;
    auto next = collect(scope_);
    if (prepared_ && next.size() == sources_.size() &&
        std::equal(next.begin(), next.end(), sources_.begin(), equal)) return;
    // Si falla, no se publica una firma nueva junto a límites antiguos.
    const auto generated = aggregate(next);
    bounds_ = generated;
    sources_ = std::move(next);
    prepared_ = true;
}

GeometryBounds Collider::localBounds() const {
    prepare();
    return bounds_;
}

WorldVolume Collider::worldVolume() const {
    return Collision::transformVolume(localBounds(), type_, transform().worldMatrix());
}

WorldVolume Collider::previewAutomatic(ColliderType type, GeometryScope scope) const {
    return Collision::transformVolume(aggregate(collect(scope)), type, transform().worldMatrix());
}

void Collider::onStart() { prepare(); }
