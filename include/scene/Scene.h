#pragma once

#include <memory>
#include <vector>

#include "collision/CollisionSystem.h"
#include "scene/GameObject.h"
#include "ui/Canvas.h"
#include "graphics/Skybox.h"
#include "graphics/FogSettings.h"

class Scene {
public:
    Scene();
    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;
    ~Scene();

    // Carga primero; si falla, conserva el cielo anterior. Devuelve referencia prestada.
    Skybox& setSkybox(const Skybox::Faces& faces);
    Skybox* skybox() { return skybox_.get(); }
    const Skybox* skybox() const { return skybox_.get(); }
    void removeSkybox();

    FogSettings& fogSettings() { return fog_; }
    const FogSettings& fogSettings() const { return fog_; }

    UI::Canvas& canvas() { return canvas_; }
    const UI::Canvas& canvas() const { return canvas_; }

    CollisionSystem& collisions() { return collisions_; }
    const CollisionSystem& collisions() const { return collisions_; }

    // La escena conserva la propiedad; los punteros devueltos no prolongan la vida del objeto.
    GameObject* createObject(std::string name);
    // Los objetos pendientes de destrucción dejan de ser visibles en esta consulta.
    GameObject* find(GameObject::ID id) const;
    std::size_t objectCount() const { return objects_.size(); }
    const std::vector<std::unique_ptr<GameObject>>& objects() const { return objects_; }

    // Marca el objeto y sus descendientes; flushDestroyed() libera su memoria fuera de callbacks.
    void destroyObject(GameObject* object);
    void flushDestroyed();
    void update(float deltaTime);

private:
    friend class AudioSystem;
    void synchronizeAudio(bool hasListener);

    FogSettings fog_;
    std::unique_ptr<Skybox> skybox_;
    UI::Canvas canvas_; // vive hasta después de destruir los componentes
    CollisionSystem collisions_;
    std::vector<std::unique_ptr<GameObject>> objects_;
    GameObject::ID nextId_ = 1;
    bool updating_ = false;
};
