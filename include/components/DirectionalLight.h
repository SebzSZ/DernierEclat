#pragma once

#include <glm/glm.hpp>

#include "scene/Component.h"

struct DirectionalShadowSettings {
    // ==============================
    // Bias y volumen fijo de la luz
    // ==============================
    bool enabled = true;
    // Tolerancia mínima perpendicular al plano receptor, en unidades mundiales.
    float minimumBias = 0.005f;
    // Factor de la huella espacial del texel, ponderado por la inclinación.
    float texelBias = 0.5f;
    glm::vec3 center{0.0f, 2.0f, 0.0f};
    float halfExtent = 15.0f;
    // Ajusta el centro lateral a texeles; no sigue a la cámara ni estabiliza rotaciones.
    bool snapToTexels = false;
    float distance = 25.0f;
    float nearPlane = 0.1f;
    float farPlane = 60.0f;
};

class DirectionalLight final : public Component {
public:
    // ==============================
    // Parámetros y proyección de la luz
    // ==============================
    glm::vec3 color{1.0f};
    float intensity = 0.9f;
    float ambient = 0.12f;
    DirectionalShadowSettings shadows;
    glm::vec3 direction() const;
    glm::mat4 lightSpaceMatrix(int resolution = 1024) const;
};
