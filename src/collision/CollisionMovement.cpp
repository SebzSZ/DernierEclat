#include "collision/CollisionMovement.h"
#include "collision/CollisionSystem.h"
#include "collision/CollisionQueries.h"
#include "components/Collider.h"
#include "scene/Scene.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>
#include <glm/gtc/constants.hpp>

namespace {
    struct Constraint {
        GameObject::ID obstacle;
        glm::dvec2 normal;
    };

    glm::vec2 project(const glm::vec2& desired, const std::vector<Constraint>& constraints) {
        const glm::dvec2 input(desired);
        const double tolerance = Collision::AxisTolerance * glm::length(input);
        const auto feasible = [&](const glm::dvec2& candidate) {
            for (const auto& constraint : constraints)
                if (glm::dot(candidate, constraint.normal) < -tolerance) return false;
            return true;
        };
        if (feasible(input)) return desired;
        // Proyección sobre un cono convexo 2D: interior, cada frontera o el origen.
        // No separa X y Z; atiende todas las normales simultáneamente.
        glm::dvec2 best(0.0);
        double bestError = glm::dot(input, input);
        for (const auto& constraint : constraints) {
            const auto candidate = input - constraint.normal * glm::dot(input, constraint.normal);
            const auto difference = candidate - input;
            const double error = glm::dot(difference, difference);
            if (error < bestError && feasible(candidate)) {
                best = candidate;
                bestError = error;
            }
        }
        return glm::vec2(best);
    }

    class Operation {
    public:
        explicit Operation(GameObject& object)
            : object_(object), system_(object.scene().collisions()), view_(system_.snapshot()) {
            source_ = view_.find(object.id());
            if (!source_)
                throw std::logic_error("[Movement] Se requiere un objeto activo con Collider habilitado.");
            local_ = object.transform().localMatrix();
            parent_ = object.parent() ? object.parent()->transform().worldMatrix() : glm::mat4(1.0f);
            const glm::dmat3 basis(parent_);
            if (glm::determinant(basis) == 0.0)
                throw std::logic_error("[Movement] La transformacion del padre debe ser invertible.");
            inverseParent_ = glm::inverse(basis);
            origin_ = glm::vec3((parent_ * local_)[3]);
            // Valida la fase antes de cambiar la pose. La pose inicial ya es real.
            system_.recordAcceptedPose(view_, object_.id());
        }

        MovementResult run(const glm::vec2& displacement, glm::quat target) {
            MovementResult result;
            if (!blocked(local_).empty()) {
                result.initialPenetration = true;
                return result;
            }
            rotate(target, result);
            const glm::dvec2 request(displacement);
            double distance = glm::length(request);
            const glm::dvec2 direction = distance > 0.0 ? request / distance : glm::dvec2(0.0);
            unsigned steps = 0;
            while (distance > 0.0 && steps++ < CollisionMovement::MaxSubsteps) {
                const double length = std::min(distance, static_cast<double>(CollisionMovement::MaxSubstep));
                translate(glm::vec2(direction * length), result);
                distance = std::max(0.0, distance - length);
            }
            if (distance > 0.0) result.budgetExceeded = true;
            result.displacement = glm::vec3((parent_ * local_)[3]) - origin_;
            return result;
        }

    private:
        WorldVolume volume(const glm::mat4& local) const {
            return Collision::transformVolume(source_->local, source_->type, parent_ * local);
        }

        std::vector<CollisionHit> blocked(const glm::mat4& candidate) const {
            auto hits = system_.contacts(view_, object_.id(), volume(candidate), CollisionFilter::Solids);
            hits.erase(std::remove_if(
                           hits.begin(), hits.end(),
                           [](const auto& hit) { return hit.contact.state != ContactState::Penetrating; }),
                       hits.end());
            return hits;
        }

        glm::mat4 displaced(const glm::mat4& start, const glm::vec2& offset) const {
            if (offset == glm::vec2(0.0f)) return start;
            const auto current = glm::dvec3((parent_ * start)[3]);
            const glm::dvec3 position(current.x + offset.x, origin_.y, current.z + offset.y);
            auto result = start;
            result[3] = glm::vec4(glm::vec3(inverseParent_ * (position - glm::dvec3(parent_[3]))), 1.0f);
            return result;
        }

        void accept(const glm::mat4& candidate) {
            if (candidate == local_) return;
            local_ = candidate;
            object_.transform().setLocalMatrix(local_);
            system_.recordAcceptedPose(view_, object_.id());
        }

        void rotate(glm::quat target, MovementResult& result) {
            const auto start = glm::normalize(object_.transform().rotation());
            if (glm::dot(start, target) < 0.0f) target = -target;
            const double dot = std::clamp(
                glm::dot(glm::normalize(glm::dquat(start)), glm::normalize(glm::dquat(target))), -1.0, 1.0);
            const double angle = 2.0 * std::acos(dot);
            if (angle < Collision::AxisTolerance) return;
            const glm::mat3 stretch = glm::transpose(glm::mat3_cast(start)) * glm::mat3(local_);
            const auto rotationPose = [&](double fraction) {
                auto candidate = local_;
                const auto q = glm::normalize(glm::slerp(start, target, static_cast<float>(fraction)));
                const auto basis = glm::mat3_cast(q) * stretch;
                for (int axis = 0; axis < 3; ++axis) candidate[axis] = glm::vec4(basis[axis], 0.0f);
                return candidate;
            };
            // Cota del radio respecto al pivote: también cubre centros desplazados
            // y una SBB conservadora que sobresalga de la caja de referencia.
            const auto& bounds = source_->local;
            double radius = 0.0;
            if (source_->type == ColliderType::SBB) {
                const glm::dmat3 s(stretch);
                double normSquared = 0.0;
                for (int i = 0; i < 3; ++i) normSquared += glm::dot(s[i], s[i]);
                radius = glm::length(s * glm::dvec3(bounds.sphere.center)) +
                         std::sqrt(normSquared) * bounds.sphere.radius;
            } else {
                for (unsigned corner = 0; corner < 8; ++corner) {
                    glm::dvec3 p;
                    for (unsigned axis = 0; axis < 3; ++axis)
                        p[axis] = (corner & (1u << axis)) ? bounds.box.max[axis] : bounds.box.min[axis];
                    radius = std::max(radius, glm::length(glm::dmat3(stretch) * p));
                }
            }
            const glm::dmat3 parentBasis(parent_);
            double parentNormSquared = 0.0;
            for (int i = 0; i < 3; ++i) parentNormSquared += glm::dot(parentBasis[i], parentBasis[i]);
            radius *= std::sqrt(parentNormSquared);
            double increment = glm::radians(static_cast<double>(CollisionMovement::MaxRotationDegrees));
            if (radius > 0.0) increment = std::min(increment, CollisionMovement::MaxSubstep / radius);
            double completed = 0.0;
            unsigned steps = 0;
            while (completed < angle && steps++ < CollisionMovement::MaxSubsteps) {
                const double next = std::min(angle, completed + increment);
                const auto candidate = rotationPose(next / angle);
                auto hits = blocked(candidate);
                if (hits.empty()) {
                    accept(candidate);
                    completed = next;
                    continue;
                }
                double lower = completed, upper = next;
                for (unsigned iteration = 0; iteration < CollisionMovement::RefinementIterations;
                     ++iteration) {
                    const double middle = (lower + upper) * 0.5;
                    if (blocked(rotationPose(middle / angle)).empty())
                        lower = middle;
                    else
                        upper = middle;
                }
                accept(rotationPose(lower / angle));
                hits = blocked(rotationPose(upper / angle));
                for (const auto& hit : hits)
                    system_.confirmSolidContact(view_, object_.id(), hit.other,
                                                -hit.contact.normal * CollisionSystem::ContactProbeDistance);
                result.rotationBlocked = true;
                return;
            }
            if (completed < angle) result.budgetExceeded = true;
        }

        void translate(glm::vec2 remaining, MovementResult& result) {
            std::vector<Constraint> constraints;
            for (unsigned iteration = 0; iteration < CollisionMovement::SlideIterations; ++iteration) {
                if (glm::dot(remaining, remaining) == 0.0f) return;
                const auto start = local_;
                const auto candidate = displaced(start, remaining);
                auto hits = blocked(candidate);
                if (hits.empty()) {
                    accept(candidate);
                    return;
                }
                result.translationBlocked = true;
                float lower = 0.0f, upper = 1.0f;
                for (unsigned refine = 0; refine < CollisionMovement::RefinementIterations; ++refine) {
                    const float middle = (lower + upper) * 0.5f;
                    if (blocked(displaced(start, remaining * middle)).empty())
                        lower = middle;
                    else
                        upper = middle;
                }
                accept(displaced(start, remaining * lower));
                const auto rejected = displaced(start, remaining * upper);
                hits = blocked(rejected);
                const auto probe = glm::vec3((parent_ * rejected)[3] - (parent_ * local_)[3]);
                const auto acceptedVolume = volume(local_);
                for (const auto& hit : hits) {
                    system_.confirmSolidContact(view_, object_.id(), hit.other, probe);
                    glm::vec3 normal = hit.contact.normal;
                    // Cerca de una tapa horizontal muy fina, SAT puede elegir Y
                    // en la pose rechazada. El contacto de la pose válida recupera
                    // la frontera lateral sin introducir movimiento vertical.
                    const auto* other = view_.find(hit.other);
                    const auto current = Collision::contact(acceptedVolume, other->world);
                    const glm::dvec2 currentHorizontal(current.normal.x, current.normal.z);
                    if (current.state != ContactState::Separated &&
                        glm::dot(currentHorizontal, currentHorizontal) > 0.0 &&
                        glm::dot(currentHorizontal, glm::dvec2(remaining)) < 0.0)
                        normal = current.normal;
                    glm::dvec2 horizontal(normal.x, normal.z);
                    const double length = glm::length(horizontal);
                    // No descartar normales casi verticales con componente XZ:
                    // normalizar en double evita dividir por su magnitud en float.
                    if (length == 0.0) continue;
                    horizontal /= length;
                    const auto existing =
                        std::find_if(constraints.begin(), constraints.end(),
                                     [&](const auto& entry) { return entry.obstacle == hit.other; });
                    if (existing == constraints.end())
                        constraints.push_back({hit.other, horizontal});
                    else
                        existing->normal = horizontal;
                }
                remaining *= 1.0f - lower;
                const auto projected = project(remaining, constraints);
                if (lower == 0.0f && projected == remaining) return;
                remaining = projected;
            }
            // Conserva la última pose válida; el resto no resuelto se descarta.
            if (glm::dot(remaining, remaining) > 0.0f) result.budgetExceeded = true;
        }

        GameObject& object_;
        CollisionSystem& system_;
        CollisionSnapshot view_;
        const CollisionParticipant* source_ = nullptr;
        glm::mat4 local_{1.0f}, parent_{1.0f};
        glm::dmat3 inverseParent_{1.0};
        glm::vec3 origin_{0.0f};
    };
}

MovementResult CollisionMovement::moveXZ(GameObject& object, const glm::vec2& displacement,
                                         const glm::quat& targetLocalRotation) {
    const double norm = glm::length(glm::dquat(targetLocalRotation));
    if (!std::isfinite(displacement.x) || !std::isfinite(displacement.y) || !std::isfinite(norm) ||
        norm == 0.0)
        throw std::invalid_argument("[Movement] Desplazamiento finito y rotacion finita no nula requeridos.");
    return Operation(object).run(displacement, glm::normalize(targetLocalRotation));
}
