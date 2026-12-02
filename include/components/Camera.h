#pragma once

#include <glm/glm.hpp>

#include "scene/Component.h"

class Camera final : public Component {
public:
    // ==============================
    // Perspectiva
    // ==============================
    Camera(float fieldOfView, float nearPlane, float farPlane);
    void setPerspective(float fieldOfView, float nearPlane, float farPlane);
    glm::mat4 projectionMatrix(float aspectRatio) const;

    // ==============================
    // Vista desde el Transform
    // ==============================
    glm::mat4 viewMatrix() const;

private:
    // ==============================
    // Estado de proyección
    // ==============================
    float fieldOfView_;
    float nearPlane_;
    float farPlane_;
};