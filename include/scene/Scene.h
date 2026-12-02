#pragma once

#include <memory>
#include <vector>

#include "scene/GameObject.h"

class Scene {
public:
    // ==============================
    // Construcción
    // ==============================
    Scene() = default;
    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    // ==============================
    // Creación y búsqueda de objetos
    // ==============================
    GameObject* createObject(std::string name);
    GameObject* find(GameObject::ID id) const;
    std::size_t objectCount() const { return objects_.size(); }
    const std::vector<std::unique_ptr<GameObject>>& objects() const { return objects_; }

    // ==============================
    // Destrucción y actualización
    // ==============================
    void destroyObject(GameObject* object);
    void flushDestroyed();
    void update(float deltaTime);

private:
    // ==============================
    // Estado interno
    // ==============================
    std::vector<std::unique_ptr<GameObject>> objects_;
    GameObject::ID nextId_ = 1;
    bool updating_ = false;
};