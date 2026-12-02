#pragma once

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "scene/Component.h"
#include "scene/Transform.h"

class Scene;

class GameObject {
public:
    // ==============================
    // Identificación
    // ==============================
    using ID = std::uint64_t;
    ID id() const { return id_; }

    // ==============================
    // Constructor y destructor
    // ==============================
    GameObject(const GameObject&) = delete;
    GameObject& operator=(const GameObject&) = delete;
    ~GameObject() = default;

    // ==============================
    // Acceso al objeto
    // ==============================
    const std::string& name() const { return name_; }
    Scene& scene() const { return *scene_; }
    Transform& transform() { return transform_; }
    const Transform& transform() const { return transform_; }
    GameObject* parent() const { return parent_; }

    // ==============================
    // Jerarquía y estado
    // ==============================
    void setParent(GameObject* parent);
    void setParent(GameObject& parent) { setParent(&parent); }
    bool isActive() const { return isActive_; }
    void setActive(bool value) { isActive_ = value; }
    bool isActiveInHierarchy() const;
    bool isPendingDestroy() const { return pendingDestroy_; }

    // ==============================
    // Componentes
    // ==============================
    // Recibe propiedad de un componente construido por una fabrica.
    Component& addComponent(std::unique_ptr<Component> component);

    // Conserva la API tipada para clases cuya definicion es visible.
    template<class T, class... Args> T& addComponent(Args&&... args) {
        static_assert(std::is_base_of<Component, T>::value, "T debe heredar de Component");
        if (pendingDestroy_)
            throw std::logic_error("[GameObject] El objeto esta pendiente de destruccion");
        auto component = std::make_unique<T>(std::forward<Args>(args)...);
        T& result = *component;
        addComponent(std::move(component));
        return result;
    }
    template<class T> T* getComponent() {
        static_assert(std::is_base_of<Component, T>::value, "[GameObject] T debe heredar de Component");
        for (auto& c : components_) {
            if (auto match = dynamic_cast<T*>(c.get()))
                return match;
        }
        return nullptr;
    }

private:
    // ==============================
    // Estado interno
    // ==============================
    friend class Scene;
    void detachForDestruction() {
        parent_ = nullptr;
        transform_.parent_ = nullptr;
    }
    GameObject(Scene& scene, ID id, std::string name);
    Scene* scene_;
    ID id_;
    std::string name_;
    Transform transform_;
    GameObject* parent_ = nullptr;
    bool isActive_ = true;
    bool pendingDestroy_ = false;
    std::vector<std::unique_ptr<Component>> components_;
};