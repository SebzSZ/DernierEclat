#pragma once

#include <memory>
#include <string>

#include "core/Input.h"
#include "core/Window.h"
#include "graphics/Renderer.h"
#include "graphics/TextureLoader.h"
#include "scene/BehaviorParameters.h"
#include "scene/Scene.h"

class Application {
public:
    // ==============================
    // Constructor y ejecución
    // ==============================
    static int launch(char* argv[], const std::string& initialScene);
    Application();
    void run();
    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    // ==============================
    // Acceso a los sistemas
    // ==============================
    TextureLoader& textures() { return textures_; }
    Scene& scene() { return scene_; }
    Input& input() { return *input_; }
    void setActiveCamera(GameObject::ID camera);

    // ==============================
    // Asignación de comportamientos registrados
    // ==============================
    Component& addBehavior(GameObject& object, const std::string& name, const BehaviorParameters& parameters = {});

private:
    // ==============================
    // Estado interno
    // ==============================
    Window window_;
    std::unique_ptr<Input> input_;
    TextureLoader textures_;
    Scene scene_;
    Renderer renderer_;
    GameObject::ID camera_ = 0;
    bool hasRun_ = false;
};