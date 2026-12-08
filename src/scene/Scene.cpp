#include <algorithm>
#include <stdexcept>

#include "scene/Scene.h"
#include "components/Animator.h"
#include "components/AudioSource.h"

Scene::Scene() : collisions_(*this) {}

Skybox& Scene::setSkybox(const Skybox::Faces& faces) {
    auto next = std::make_unique<Skybox>(faces);
    skybox_.swap(next);
    return *skybox_;
}

void Scene::removeSkybox() { skybox_.reset(); }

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

    // Una sola instantánea de componentes para actualización y notificaciones.
    // Los componentes creados durante callbacks empiezan en el próximo frame.
    std::vector<Component*> frame;
    for (const auto& object : objects_)
        for (const auto& component : object->components_) frame.push_back(component.get());
    updating_ = true;
    try {
        collisions_.beginFrame(frame);
        for (auto* component : frame) {
            if (!component->enabled_ || !component->owner_->isActiveInHierarchy()) continue;
            if (!component->started_) {
                component->started_ = true;
                component->onStart();
            }
            if (component->enabled_ && component->owner_->isActiveInHierarchy())
                component->onUpdate(deltaTime);
        }
        // Mantener una evaluación de animación por instancia, después de scripts.
        for (auto* component : frame) {
            auto* animator = dynamic_cast<Animator*>(component);
            if (animator && animator->isEnabled() && animator->object().isActiveInHierarchy())
                animator->advance(deltaTime);
        }
        // Recopilar volúmenes finales, resolver relaciones y despachar la cola.
        // updating_ sigue siendo true: no se permite flush ni update recursivo.
        collisions_.finishFrame();
    } catch (...) {
        collisions_.abortFrame();
        updating_ = false;
        throw;
    }
    updating_ = false;
    flushDestroyed();
}


// Incluye componentes/objetos desactivados: también deben recibir stop().
// Se ejecuta después de update(), nunca mientras se despachan callbacks.
void Scene::synchronizeAudio(bool hasListener) {
    for (const auto& object : objects_)
        for (const auto& component : object->components_)
            if (auto* source=dynamic_cast<AudioSource*>(component.get()))
                source->synchronize(hasListener);
}
