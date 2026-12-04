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
    // Consulta de la transformación local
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
    void setScale(float uniform);

    // ==============================
    // Traslación en el padre y rotación local
    // ==============================
    // offset se expresa en los ejes del padre; en un objeto raíz, en los del mundo.
    void translate(const glm::vec3& offset);
    // El ángulo se expresa en grados y el eje pertenece al espacio local del objeto.
    void rotate(float degrees, const glm::vec3& axis);

    // ==============================
    // Matrices de transformación
    // ==============================
    void setLocalMatrix(const glm::mat4& matrix);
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
    bool exactMatrix_ = false;
    glm::mat4 importedMatrix_{1};
};