#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

#include "components/DirectionalLight.h"
#include "scene/GameObject.h"

// ==============================
// Orientación y volumen de sombras
// ==============================
glm::vec3 DirectionalLight::direction() const {
    // Compone cuaterniones para que la escala de la jerarquía no altere la dirección.
    glm::quat rotation(1.0f, 0.0f, 0.0f, 0.0f);
    for (auto* current = &object(); current; current = current->parent())
        rotation = current->transform().rotation() * rotation;
    return glm::normalize(rotation * glm::vec3(0.0f, 0.0f, -1.0f));
}

glm::mat4 DirectionalLight::lightSpaceMatrix() const {
    // El volumen usa center, distance y halfExtent; no sigue a la cámara
    // ni utiliza la posición del objeto que contiene la luz.
    const auto& s = shadows;
    const auto rays = direction();
    // Evita que el eje vertical sea paralelo a los rayos y degenere la base de lookAt.
    const auto up = std::abs(glm::dot(rays, glm::vec3(0, 1, 0))) > 0.99f ? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0);
    return glm::ortho(-s.halfExtent, s.halfExtent, -s.halfExtent, s.halfExtent, s.nearPlane, s.farPlane) *
           glm::lookAt(s.center - rays * s.distance, s.center, up);
}
