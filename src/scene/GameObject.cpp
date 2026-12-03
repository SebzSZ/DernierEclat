#include <algorithm>

#include "scene/GameObject.h"

// ==============================
// Construcción y desvinculación
// ==============================
GameObject::GameObject(Scene& scene, ID id, std::string name)
    : scene_(&scene), id_(id), name_(std::move(name)) {}

GameObject::~GameObject() {
    if (parent_) {
        auto& siblings = parent_->children_;
        siblings.erase(std::remove(siblings.begin(), siblings.end(), this), siblings.end());
        parent_ = nullptr;
    }
    for (auto* child : children_) {
        child->parent_ = nullptr;
        child->transform_.parent_ = nullptr;
    }
    children_.clear();
}

Component& GameObject::addComponent(std::unique_ptr<Component> component) {
    if (pendingDestroy_)
        throw std::logic_error("[GameObject] El objeto esta pendiente de destruccion");
    if (!component) throw std::invalid_argument("[GameObject] Componente nulo.");
    if (component->owner_)
        throw std::logic_error("[GameObject] El componente ya tiene propietario");
    Component& result = *component;
    components_.push_back(std::move(component));
    result.owner_ = this;
    return result;
}

// ==============================
// Jerarquía
// ==============================
void GameObject::setParent(GameObject* parent) {
    if (parent_ == parent) return;
    if (pendingDestroy_ || (parent && parent->pendingDestroy_))
        throw std::logic_error("[GameObject] Objeto o padre pendientes de destrucción.");
    if (parent && parent->scene_ != scene_)
        throw std::logic_error("[GameObject] El padre pertenece a otra escena.");
    for (auto* ancestor = parent; ancestor; ancestor = ancestor->parent_)
        if (ancestor == this) throw std::logic_error("[GameObject] Ciclo en la jerarquia");

    if (parent_) {
        auto& siblings = parent_->children_;
        siblings.erase(std::remove(siblings.begin(), siblings.end(), this), siblings.end());
    }

    parent_ = parent;
    transform_.parent_ = parent ? &parent->transform_ : nullptr;

    if (parent_) {
        parent_->children_.push_back(this);
    }
}

// Un ancestro inactivo o pendiente de destrucción desactiva todo su subárbol.
bool GameObject::isActiveInHierarchy() const {
    for (auto* current = this; current; current = current->parent_)
        if (!current->isActive_ || current->pendingDestroy_) return false;
    return true;
}