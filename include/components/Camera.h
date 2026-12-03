#pragma once

#include <glm/glm.hpp>

#include "scene/Component.h"

class Camera final : public Component {
public:
    // ==============================
    // Perspectiva
    // ==============================
    // FOV vertical en grados; planos cercano y lejano en unidades del mundo.
    Camera(float fieldOfView, float nearPlane, float farPlane);
    void setPerspective(float fieldOfView, float nearPlane, float farPlane);
    glm::mat4 projectionMatrix(float aspectRatio) const;

    // Requiere una transformación mundial invertible; incluye la escala heredada.
    glm::mat4 viewMatrix() const;

private:
    // ==============================
    // Estado de proyección
    // ==============================
    float fieldOfView_;
    float nearPlane_;
    float farPlane_;
};