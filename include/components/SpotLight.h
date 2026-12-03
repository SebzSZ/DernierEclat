#pragma once

#include <glm/glm.hpp>

#include "scene/Component.h"

struct SpotShadowSettings {
    // ==============================
    // Profundidad proyectada de la luz cónica
    // ==============================
    bool enabled = true;
    float nearPlane = 0.1f;
    float minimumBias = 0.00015f;
    float slopeBias = 0.0008f;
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
    void validate() const;
    glm::vec3 position() const;
    glm::vec3 direction() const;
    glm::mat4 lightSpaceMatrix() const;
};
