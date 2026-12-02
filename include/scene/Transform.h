#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

class GameObject;

class Transform {
public:
    // ==============================
    // Construcción
    // ==============================
    Transform() = default;
    Transform(const Transform&) = delete;
    Transform& operator=(const Transform&) = delete;

    // ==============================
    // Atributos
    // ==============================
    const glm::vec3& position() const { return position_; }
    const glm::quat& rotation() const { return rotation_; }
    const glm::vec3& scale() const { return scale_; }
    
    // ==============================
    // Transformaciones locales
    // ==============================
    void setPosition(const glm::vec3& value);
    void setRotation(const glm::quat& value);
    void setRotation(const glm::vec3& degrees);
    void setScale(const glm::vec3& value);
    
    // ==============================
    // Movimiento local
    // ==============================
    void translate(const glm::vec3& offset);
    void rotate(float degrees, const glm::vec3& axis);

    // ==============================
    // Matrices de transformación
    // ==============================
    glm::mat4 localMatrix() const;
    glm::mat4 worldMatrix() const;
    glm::vec3 worldPosition() const;

private:
    // ==============================
    // Estado interno
    // ==============================
    friend class GameObject;
    glm::vec3 position_{0.0f};
    glm::quat rotation_{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 scale_{1.0f};
    const Transform* parent_ = nullptr;
};