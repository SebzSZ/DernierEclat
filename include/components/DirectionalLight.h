#pragma once

#include <glm/glm.hpp>

#include "scene/Component.h"

struct ShadowSettings {
    // ==============================
    // Resolución, filtrado y volumen fijo
    // ==============================
    int resolution = 1024;
    bool filtered = true;
    float minimumBias = 0.0003f;
    float slopeBias = 0.0015f;
    glm::vec3 center{0.0f, 2.0f, 0.0f};
    float halfExtent = 15.0f;
    float distance = 25.0f;
    float nearPlane = 0.1f;
    float farPlane = 60.0f;
};

class DirectionalLight final : public Component {
public:
    // ==============================
    // Parámetros de la única luz direccional
    // ==============================
    glm::vec3 color{1.0f};
    float intensity = 0.9f;
    float ambient = 0.12f;
    ShadowSettings shadows;
    glm::vec3 direction() const;
    glm::mat4 lightSpaceMatrix() const;
};
