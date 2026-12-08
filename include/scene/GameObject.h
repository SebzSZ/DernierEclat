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
class Model;

class GameObject {
public:
    // ==============================
    // Identidad y acceso al objeto
    // ==============================
    using ID = std::uint64_t;
    ID id() const { return id_; }

    GameObject(const GameObject&) = delete;
    GameObject& operator=(const GameObject&) = delete;
    ~GameObject();
    const std::vector<GameObject*>& children() const { return children_; }

    const std::string& name() const { return name_; }
    Scene& scene() const { return *scene_; }
    Transform& transform() { return transform_; }
    const Transform& transform() const { return transform_; }
    GameObject* parent() const { return parent_; }
    glm::mat4 geometryLocalMatrix() const;

    // ==============================
    // Jerarquía y estado
    // ==============================
    // Conserva la transformación local al cambiar de padre; la transformación
    // mundial puede cambiar. No admite ciclos ni padres de otra escena.
    void setParent(GameObject* parent);
    void setParent(GameObject& parent) { setParent(&parent); }
    bool isActive() const { return isActive_; }
    void setActive(bool value) { isActive_ = value; }
    bool isActiveInHierarchy() const;
    bool isPendingDestroy() const { return pendingDestroy_; }

    // ==============================
    // Componentes
    // ==============================
    // Recibe la propiedad de un componente construido por una fábrica.
    Component& addComponent(std::unique_ptr<Component> component);

    // Construye y adjunta el componente cuando su tipo concreto es visible.
    template<class T, class... Args> T& addComponent(Args&&... args) {
        static_assert(std::is_base_of<Component, T>::value, "T debe heredar de Component");
        if (pendingDestroy_)
            throw std::logic_error("[GameObject] El objeto esta pendiente de destruccion");
        auto component = std::make_unique<T>(std::forward<Args>(args)...);
        T& result = *component;
        addComponent(std::move(component));
        return result;
    }
    // Devuelve la primera coincidencia compatible, aunque esté deshabilitada.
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
    friend class Model;
    std::shared_ptr<const Model> geometryModel_;
    std::size_t geometryNode_ = 0;
    void detachForDestruction() {
        parent_ = nullptr;
        transform_.parent_ = nullptr;
        children_.clear();
    }
    GameObject(Scene& scene, ID id, std::string name);
    Scene* scene_;
    ID id_;
    std::string name_;
    Transform transform_;
    GameObject* parent_ = nullptr;
    bool isActive_ = true;
    bool pendingDestroy_ = false;
    // La escena posee este objeto y el objeto posee sus componentes.
    // Los enlaces padre/hijos no transfieren propiedad ni prolongan su vida.
    std::vector<std::unique_ptr<Component>> components_;
    std::vector<GameObject*> children_;
};