#include <algorithm>
#include <stdexcept>

#include "scene/Scene.h"
#include "components/Animator.h"

Scene::~Scene() {
    // Rompe primero los enlaces de jerarquía para que ningún destructor
    // recorra objetos ya liberados, independientemente de su orden de creación.
    for (auto& object : objects_) {
        object->detachForDestruction();
    }
    objects_.clear();
}

// ==============================
// Creación y consulta de objetos
// ==============================
GameObject* Scene::createObject(std::string name) {
    auto object = std::unique_ptr<GameObject>(new GameObject(*this, nextId_++, std::move(name)));
    auto* result = object.get();
    objects_.push_back(std::move(object));
    return result;
}

GameObject* Scene::find(GameObject::ID id) const {
    for (const auto& object : objects_)
        if (object->id() == id && !object->isPendingDestroy()) return object.get();
    return nullptr;
}

// ==============================
// Destrucción diferida
// ==============================
void Scene::destroyObject(GameObject* object) {
    if (!object) throw std::invalid_argument("[Scene] El objeto es nullptr");
    if (&object->scene() != this)
        throw std::invalid_argument("[Scene] El objeto no pertenece a esta escena");

    // Marca todo el subárbol; la memoria permanece viva hasta flushDestroyed().
    std::vector<GameObject*> stack{object};
    while (!stack.empty()) {
        GameObject* current = stack.back();
        stack.pop_back();
        if (current->pendingDestroy_) continue;
        current->pendingDestroy_ = true;
        for (auto* child : current->children_) {
            stack.push_back(child);
        }
    }
}

void Scene::flushDestroyed() {
    if (updating_)
        throw std::logic_error("[Scene] No destruir dentro de callbacks");
    objects_.erase(
        std::remove_if(objects_.begin(), objects_.end(),
                       [](const auto& object) { return object->isPendingDestroy(); }),
        objects_.end()
    );
}

// ==============================
// Actualización de componentes
// ==============================
void Scene::update(float deltaTime) {
    if (updating_) throw std::logic_error("[Scene] La actualizacion no es reentrante");
     if (deltaTime < 0.0f)
        throw std::invalid_argument("[Scene] deltaTime no puede ser negativo");

    // Captura los componentes al inicio: los añadidos durante callbacks no reciben
    // callbacks hasta la siguiente actualización. Las bajas se liberan al finalizar
    // normalmente; una excepción restablece updating_ pero no vacía los pendientes.
    std::vector<Component*> frame;
    for (const auto& object : objects_)
        for (const auto& component : object->components_) frame.push_back(component.get());
    updating_ = true;
    try {
        for (auto* component : frame) {
            if (!component->enabled_ || !component->owner_->isActiveInHierarchy()) continue;
            if (!component->started_) {
                component->started_ = true;
                component->onStart();
            }
            // onStart() puede deshabilitar el componente o solicitar destruir su objeto.
            if (component->enabled_ && component->owner_->isActiveInHierarchy())
                component->onUpdate(deltaTime);
        }
        // Segunda fase: una evaluación por instancia, después de los scripts.
        for (auto* component : frame) {
            auto* animator = dynamic_cast<Animator*>(component);
            if (animator && animator->isEnabled() && animator->object().isActiveInHierarchy())
                animator->advance(deltaTime);
        }
    } catch (...) {
        updating_ = false;
        throw;
    }
    updating_ = false;
    flushDestroyed();
}
