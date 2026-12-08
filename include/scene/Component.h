#pragma once

#include <cstdint>

#include "collision/CollisionEvents.h"
#include "collision/CollisionTypes.h"

class GameObject;
class Transform;
class Scene;

class Component {
public:
    // ==============================
    // Constructor y destructor
    // ==============================
    Component() = default;
    Component(const Component&) = delete;
    Component& operator=(const Component&) = delete;
    virtual ~Component() = default;

    // ==============================
    // Acceso al objeto y estado
    // ==============================
    // Requieren haber adjuntado el componente: no están disponibles en su constructor.
    GameObject& object() const;
    Transform& transform() const;

    bool isEnabled() const { return enabled_; }
    void setEnabled(bool value) { enabled_ = value; }

protected:
    // ==============================
    // Ciclo de vida
    // ==============================
    // Se ejecuta una vez al llegar al componente habilitado en una jerarquía activa.
    virtual void onStart() {}
    // Recibe tiempo en segundos; solo se invoca mientras componente y jerarquía están activos.
    virtual void onUpdate(float deltaTime) { (void)deltaTime; }
    // other es un GameObject::ID.
    virtual void onCollision(CollisionPhase phase, std::uint64_t other, const Contact& contact) {
        (void)phase; (void)other; (void)contact;
    }
    virtual void onTrigger(CollisionPhase phase, std::uint64_t other) {
        (void)phase; (void)other;
    }

private:
    // ==============================
    // Estado interno
    // ==============================
    friend class GameObject;
    GameObject* owner_ = nullptr;
    friend class Scene;
    friend class CollisionSystem;
    bool enabled_ = true;
    bool started_ = false;
};