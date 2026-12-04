#include <glm/gtc/matrix_transform.hpp>
#include <stdexcept>
#include <glm/gtx/matrix_decompose.hpp>

#include "scene/Transform.h"

// ==============================
// Transformaciones locales
// ==============================
void Transform::setPosition(const glm::vec3& value) {
    exactMatrix_ = false;
    position_ = value;
}

void Transform::setRotation(const glm::quat& value) {
    if (glm::dot(value, value) < 1e-12f)
        throw std::invalid_argument("[Transform] El cuaternión no puede ser nulo.");

    exactMatrix_ = false;
    rotation_ = glm::normalize(value);
}

void Transform::setRotation(const glm::vec3& degrees) {
    setRotation(glm::quat(glm::radians(degrees)));
}

void Transform::setScale(const glm::vec3& value) {
    exactMatrix_ = false;
    scale_ = value;
}

void Transform::setScale(float uniform) {
    exactMatrix_ = false;
    scale_ = glm::vec3(uniform);
}

// ==============================
// Traslación en el padre y rotación local
// ==============================
void Transform::translate(const glm::vec3& offset) {
    // El desplazamiento se expresa en los ejes del padre.
    setPosition(position_ + offset);
}

void Transform::rotate(float degrees, const glm::vec3& axis) {
    if (glm::dot(axis, axis) < 1e-12f)
        throw std::invalid_argument("[Transform] El eje de rotación no puede ser nulo.");

    const auto delta = glm::angleAxis(glm::radians(degrees), glm::normalize(axis));
    // El orden de multiplicación conserva el giro en ejes locales.
    setRotation(rotation_ * delta);
}

// ==============================
// Matrices de transformación
// ==============================
void Transform::setLocalMatrix(const glm::mat4& matrix) {
    importedMatrix_ = matrix;
    exactMatrix_ = true;
    glm::vec3 skew; glm::vec4 perspective;
    glm::decompose(matrix, scale_, rotation_, position_, skew, perspective);
}

glm::mat4 Transform::localMatrix() const {
    if (exactMatrix_) return importedMatrix_;
    const auto translation = glm::translate(glm::mat4(1.0f), position_);
    const auto rotation = glm::mat4_cast(rotation_);
    const auto scale = glm::scale(glm::mat4(1.0f), scale_);

    // Con vectores columna, T * R * S aplica primero escala, después giro y traslación.
    return translation * rotation * scale;
}

// Compone los ancestros recursivamente en cada consulta; no mantiene una caché.
glm::mat4 Transform::worldMatrix() const {
    return parent_ ? parent_->worldMatrix() * localMatrix() : localMatrix();
}

glm::vec3 Transform::worldPosition() const {
    return glm::vec3(worldMatrix()[3]);
}
