#pragma once

#include <glm/glm.hpp>

#include "scene/Component.h"

struct SpotShadowSettings {
    // ==============================
    // Profundidad proyectada de la luz cónica
    // ==============================
    bool enabled = true;
    float nearPlane = 0.1f;
    // Tolerancia mínima perpendicular al plano receptor, en unidades mundiales.
    float minimumBias = 0.005f;
    // Factor de la huella espacial del texel, ponderado por la inclinación.
    float texelBias = 0.5f;
};

class SpotLight final : public Component {
public:
    // ==============================
    // Parámetros y proyección de la luz
    // ==============================
    glm::vec3 color{1.0f};
    float intensity = 3.0f;
    float range = 15.0f;
    float innerAngle = 20.0f;
    float outerAngle = 30.0f;
    SpotShadowSettings shadows;
    glm::vec3 position() const;
    glm::vec3 direction() const;
    glm::mat4 lightSpaceMatrix() const;
};
