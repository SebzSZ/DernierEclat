#include <glm/gtc/matrix_transform.hpp>
#include <stdexcept>

#include "components/Camera.h"
#include "scene/Transform.h"

// ==============================
// Configuración de perspectiva
// ==============================
Camera::Camera(float fieldOfView, float nearPlane, float farPlane) {
    setPerspective(fieldOfView, nearPlane, farPlane);
}

void Camera::setPerspective(float fieldOfView, float nearPlane, float farPlane) {
    if (fieldOfView <= 0 || fieldOfView >= 179 || nearPlane <= 0 || farPlane <= nearPlane)
        throw std::invalid_argument("[Camera] Perspectiva inválida.");
    fieldOfView_ = fieldOfView;
    nearPlane_ = nearPlane;
    farPlane_ = farPlane;
}

glm::mat4 Camera::projectionMatrix(float aspectRatio) const {
    if (aspectRatio <= 0)
        throw std::invalid_argument("[Camera] El aspecto debe ser positivo.");
    return glm::perspective(glm::radians(fieldOfView_), aspectRatio, nearPlane_, farPlane_);
}

// Invierte la transformación mundial completa, incluida la escala heredada.
// El Transform de la cámara debe producir una matriz invertible.
glm::mat4 Camera::viewMatrix() const {
    return glm::inverse(transform().worldMatrix());
}