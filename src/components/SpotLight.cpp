#include <cmath>
#include <glm/gtc/matrix_transform.hpp>
#include <stdexcept>

#include "components/SpotLight.h"
#include "scene/GameObject.h"

// ==============================
// Parámetros y proyección de la luz
// ==============================
void SpotLight::validate() const {
    if (intensity < 0 || shadows.nearPlane <= 0 || range <= shadows.nearPlane ||
        innerAngle < 0 || outerAngle <= innerAngle || outerAngle >= 89.0f ||
        shadows.minimumBias < 0 || shadows.slopeBias < 0)
        throw std::invalid_argument("[SpotLight] Usa 0 <= interior < exterior < 89 grados y alcance > plano cercano > 0.");
}
glm::vec3 SpotLight::position() const { return transform().worldPosition(); }

// Compone cuaterniones para que la escala de la jerarquía no altere la dirección.
glm::vec3 SpotLight::direction() const {
    glm::quat rotation(1.0f, 0.0f, 0.0f, 0.0f);
    for (auto* current = &object(); current; current = current->parent())
        rotation = current->transform().rotation() * rotation;
    return glm::normalize(rotation * glm::vec3(0, 0, -1));
}

glm::mat4 SpotLight::lightSpaceMatrix() const {
    validate();
    const auto rays = direction();
    // Evita una base de lookAt degenerada cuando los rayos son paralelos al eje vertical.
    const auto up = std::abs(glm::dot(rays, glm::vec3(0,1,0))) > 0.99f
        ? glm::vec3(0,0,1) : glm::vec3(0,1,0);
    // La perspectiva requiere la apertura completa: outerAngle es un semiángulo.
    return glm::perspective(glm::radians(2.0f * outerAngle), 1.0f, shadows.nearPlane, range) *
           glm::lookAt(position(), position() + rays, up);
}
