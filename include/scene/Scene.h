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
    ~Scene();

    // ==============================
    // Creación y búsqueda de objetos
    // ==============================
    // La escena conserva la propiedad; los punteros devueltos no prolongan la vida del objeto.
    GameObject* createObject(std::string name);
    // Los objetos pendientes de destrucción dejan de ser visibles en esta consulta.
    GameObject* find(GameObject::ID id) const;
    std::size_t objectCount() const { return objects_.size(); }
    const std::vector<std::unique_ptr<GameObject>>& objects() const { return objects_; }

    // ==============================
    // Destrucción y actualización
    // ==============================
    // Marca el objeto y sus descendientes; flushDestroyed() libera su memoria fuera de callbacks.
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