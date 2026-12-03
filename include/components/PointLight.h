#pragma once

#include <array>
#include <glm/glm.hpp>

#include "scene/Component.h"

struct PointShadowSettings {
    // ==============================
    // Configuración de sombras puntuales
    // ==============================
    bool enabled = true;
    float nearPlane = 0.1f;
    float minimumBias = 0.005f;
    float slopeBias = 0.01f;
};

class PointLight final : public Component {
public:
    // ==============================
    // Propiedades de la luz puntual
    // ==============================
    glm::vec3 color{1.0f};
    float intensity = 2.0f;
    float range = 12.0f;
    PointShadowSettings shadows;
    void validate() const;
    glm::vec3 position() const;
    std::array<glm::mat4, 6> shadowMatrices() const;
};
