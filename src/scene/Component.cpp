#include <stdexcept>

#include "scene/Component.h"
#include "scene/GameObject.h"

// ==============================
// Acceso al objeto propietario
// ==============================
// El propietario se asigna al adjuntar el componente, después de construirlo.
GameObject& Component::object() const {
    if (!owner_) {
        throw std::runtime_error("[Component] El componente no tiene un GameObject propietario");
    }
    return *owner_;
}

Transform& Component::transform() const {
    return object().transform();
}