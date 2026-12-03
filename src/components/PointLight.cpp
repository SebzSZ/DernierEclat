#include <glm/gtc/matrix_transform.hpp>
#include <stdexcept>

#include "components/PointLight.h"
#include "scene/Transform.h"

// ==============================
// Parámetros y posición global
// ==============================
void PointLight::validate() const {
    if (intensity < 0 || shadows.nearPlane <= 0 || range <= shadows.nearPlane || shadows.minimumBias < 0 || shadows.slopeBias < 0)
        throw std::invalid_argument("[PointLight] Intensidad, alcance, plano cercano o bias inválidos.");
}
glm::vec3 PointLight::position() const { return transform().worldPosition(); }

// Las seis vistas de 90 grados cubren el entorno desde la posición de la luz.
std::array<glm::mat4, 6> PointLight::shadowMatrices() const {
    validate();
    const auto p = position();
    const auto projection = glm::perspective(glm::radians(90.0f), 1.0f, shadows.nearPlane, range);
    // Orden compartido con ShadowCubeMap: +X, -X, +Y, -Y, +Z, -Z.
    // Los vectores up mantienen la orientación de cada cara al muestrear el cubemap.
    const glm::vec3 directions[] = {{1,0,0}, {-1,0,0}, {0,1,0}, {0,-1,0}, {0,0,1}, {0,0,-1}};
    const glm::vec3 up[] = {{0,-1,0}, {0,-1,0}, {0,0,1}, {0,0,-1}, {0,-1,0}, {0,-1,0}};
    std::array<glm::mat4, 6> matrices;
    for (int face = 0; face < 6; ++face)
        matrices[face] = projection * glm::lookAt(p, p + directions[face], up[face]);
    return matrices;
}
