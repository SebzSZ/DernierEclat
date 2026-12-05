#include <glm/gtc/matrix_transform.hpp>

#include "components/Camera.h"
#include "scene/Transform.h"

// ==============================
// Configuración de perspectiva
// ==============================
Camera::Camera(float fieldOfView, float nearPlane, float farPlane) {
    setPerspective(fieldOfView, nearPlane, farPlane);
}

void Camera::setPerspective(float fieldOfView, float nearPlane, float farPlane) {
    fieldOfView_ = fieldOfView;
    nearPlane_ = nearPlane;
    farPlane_ = farPlane;
}

glm::mat4 Camera::projectionMatrix(float aspectRatio) const {
    return glm::perspective(glm::radians(fieldOfView_), aspectRatio, nearPlane_, farPlane_);
}

glm::mat4 Camera::viewMatrix() const {
    return glm::inverse(transform().worldMatrix());
}