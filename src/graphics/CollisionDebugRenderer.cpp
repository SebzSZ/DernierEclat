#include <cmath>
#include <stdexcept>
#include <type_traits>
#include <utility>

#include <glm/gtc/constants.hpp>
#include <glm/gtc/quaternion.hpp>

#include "components/Collider.h"
#include "graphics/CollisionDebugRenderer.h"
#include "scene/Scene.h"

namespace {
    struct RestoreBindings {
        GLint vao = 0, arrayBuffer = 0;
        RestoreBindings() {
            glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
            glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &arrayBuffer);
        }
        ~RestoreBindings() {
            glBindVertexArray(static_cast<GLuint>(vao));
            glBindBuffer(GL_ARRAY_BUFFER, static_cast<GLuint>(arrayBuffer));
        }
    };

    struct RestoreDrawState {
        GLint program = 0, vao = 0;
        GLboolean depthTest = GL_FALSE, depthWrite = GL_FALSE, blend = GL_FALSE;
        GLfloat lineWidth = 1.0f;
        RestoreDrawState() {
            glGetIntegerv(GL_CURRENT_PROGRAM, &program);
            glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
            depthTest = glIsEnabled(GL_DEPTH_TEST);
            blend = glIsEnabled(GL_BLEND);
            glGetBooleanv(GL_DEPTH_WRITEMASK, &depthWrite);
            glGetFloatv(GL_LINE_WIDTH, &lineWidth);
        }
        ~RestoreDrawState() {
            glUseProgram(static_cast<GLuint>(program));
            glBindVertexArray(static_cast<GLuint>(vao));
            glDepthMask(depthWrite);
            if (depthTest)
                glEnable(GL_DEPTH_TEST);
            else
                glDisable(GL_DEPTH_TEST);
            if (blend)
                glEnable(GL_BLEND);
            else
                glDisable(GL_BLEND);
            glLineWidth(lineWidth);
        }
    };

    std::vector<glm::vec3> boxLines() {
        std::vector<glm::vec3> result;
        result.reserve(24);
        for (unsigned corner = 0; corner < 8; ++corner) {
            const glm::vec3 start((corner & 1) ? 1.0f : -1.0f, (corner & 2) ? 1.0f : -1.0f,
                                  (corner & 4) ? 1.0f : -1.0f);
            for (unsigned axis = 0; axis < 3; ++axis) {
                if (corner & (1u << axis)) continue;
                auto end = start;
                end[axis] = 1.0f;
                result.push_back(start);
                result.push_back(end);
            }
        }
        return result;
    }

    std::vector<glm::vec3> sphereLines() {
        constexpr unsigned Meridians = 12;
        constexpr unsigned LatitudeSteps = 16;
        constexpr unsigned ParallelSteps = 8;
        constexpr unsigned CircleSegments = 32;
        const double pi = glm::pi<double>();
        const auto point = [](double latitude, double longitude) {
            const double radius = std::sin(latitude);
            return glm::vec3(radius * std::cos(longitude), std::cos(latitude), radius * std::sin(longitude));
        };
        std::vector<glm::vec3> result;
        result.reserve(2 * (Meridians * LatitudeSteps + (ParallelSteps - 1) * CircleSegments));
        for (unsigned meridian = 0; meridian < Meridians; ++meridian) {
            const double longitude = 2.0 * pi * meridian / Meridians;
            for (unsigned step = 0; step < LatitudeSteps; ++step) {
                result.push_back(step == 0 ? glm::vec3(0, 1, 0)
                                           : point(pi * step / LatitudeSteps, longitude));
                result.push_back(step + 1 == LatitudeSteps
                                     ? glm::vec3(0, -1, 0)
                                     : point(pi * (step + 1) / LatitudeSteps, longitude));
            }
        }
        for (unsigned parallel = 1; parallel < ParallelSteps; ++parallel) {
            const double latitude = pi * parallel / ParallelSteps;
            for (unsigned segment = 0; segment < CircleSegments; ++segment) {
                result.push_back(point(latitude, 2.0 * pi * segment / CircleSegments));
                result.push_back(
                    point(latitude, 2.0 * pi * ((segment + 1) % CircleSegments) / CircleSegments));
            }
        }
        return result;
    }

    glm::mat4 volumeMatrix(const WorldVolume& volume) {
        // Solo parametriza el volumen mundial ya detectado. No usa el Transform
        // del objeto, la geometría del modelo ni una segunda generación de límites.
        return std::visit(
            [](const auto& shape) {
                using T = std::decay_t<decltype(shape)>;
                glm::dmat4 result(1.0);
                if constexpr (std::is_same_v<T, AABB>) {
                    const auto center = (glm::dvec3(shape.min) + glm::dvec3(shape.max)) * 0.5;
                    const auto half = (glm::dvec3(shape.max) - glm::dvec3(shape.min)) * 0.5;
                    for (int axis = 0; axis < 3; ++axis) result[axis][axis] = half[axis];
                    result[3] = glm::dvec4(center, 1.0);
                } else if constexpr (std::is_same_v<T, SBB>) {
                    for (int axis = 0; axis < 3; ++axis) result[axis][axis] = shape.radius;
                    result[3] = glm::dvec4(shape.center, 1.0);
                } else {
                    // Misma normalización de orientación que CollisionQueries.
                    const auto axes = glm::mat3_cast(glm::normalize(glm::dquat(shape.orientation)));
                    for (int axis = 0; axis < 3; ++axis)
                        result[axis] =
                            glm::dvec4(axes[axis] * static_cast<double>(shape.halfExtents[axis]), 0.0);
                    result[3] = glm::dvec4(shape.center, 1.0);
                }
                return glm::mat4(result);
            },
            volume);
    }
}

CollisionDebugRenderer::Lines::~Lines() {
    if (vbo) glDeleteBuffers(1, &vbo);
    if (vao) glDeleteVertexArrays(1, &vao);
}

void CollisionDebugRenderer::Lines::upload(const std::vector<glm::vec3>& vertices) {
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    if (!vao || !vbo)
        throw std::runtime_error("[CollisionDebug] No se pudieron crear los buffers de lineas.");
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    const auto bytes = static_cast<GLsizeiptr>(vertices.size() * sizeof(glm::vec3));
    glBufferData(GL_ARRAY_BUFFER, bytes, vertices.data(), GL_STATIC_DRAW);
    GLint64 allocated = 0;
    glGetBufferParameteri64v(GL_ARRAY_BUFFER, GL_BUFFER_SIZE, &allocated);
    if (allocated != bytes)
        throw std::runtime_error("[CollisionDebug] Fallo al reservar la geometria de lineas.");
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
    count = static_cast<GLsizei>(vertices.size());
}

void CollisionDebugRenderer::Lines::swap(Lines& other) noexcept {
    std::swap(vao, other.vao);
    std::swap(vbo, other.vbo);
    std::swap(count, other.count);
}

void CollisionDebugRenderer::initialize(const std::filesystem::path& assets) {
    if (shader_) throw std::logic_error("[CollisionDebug] initialize ya se ejecuto.");
    RestoreBindings restore;
    auto shader =
        std::make_unique<ShaderProgram>(assets / "shaders/collision.vert", assets / "shaders/collision.frag");
    Lines box, sphere;
    box.upload(boxLines());
    sphere.upload(sphereLines());
    box_.swap(box);
    sphere_.swap(sphere);
    shader_ = std::move(shader);
}

void CollisionDebugRenderer::render(const Scene& scene, const glm::mat4& view, const glm::mat4& projection) {
    if (!enabled_) return;
    if (!shader_) throw std::logic_error("[CollisionDebug] Falta initialize.");
    const auto& participants = scene.collisions().detectedSnapshot().participants();
    if (participants.empty()) return;

    RestoreDrawState restore;
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_BLEND);
    glLineWidth(1.0f);
    shader_->use();
    shader_->setMatrix4("uView", view);
    shader_->setMatrix4("uProjection", projection);
    for (const auto& participant : participants) {
        // Una notificación puede haber destruido/deshabilitado al participante.
        // Resolver el ID tras el flush evita retener objetos o dibujar bajas.
        auto* object = scene.find(participant.id);
        if (!object || !object->isActiveInHierarchy()) continue;
        auto* collider = object->getComponent<Collider>();
        if (!collider || !collider->isEnabled()) continue;
        const auto& lines = std::holds_alternative<SBB>(participant.world) ? sphere_ : box_;
        shader_->setMatrix4("uModel", volumeMatrix(participant.world));
        glBindVertexArray(lines.vao);
        glDrawArrays(GL_LINES, 0, lines.count);
    }
}
