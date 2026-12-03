#pragma once

#include <glm/glm.hpp>

#include "scene/Component.h"

struct DirectionalShadowSettings {
    // ==============================
    // Bias y volumen fijo de la luz
    // ==============================
    bool enabled = true;
    float minimumBias = 0.0008f;
    float slopeBias = 0.004f;
    glm::vec3 center{0.0f, 2.0f, 0.0f};
    float halfExtent = 15.0f;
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
    glm::mat4 lightSpaceMatrix() const;
};
