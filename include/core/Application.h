#pragma once

#include <memory>
#include <string>

#include "ui/CanvasRenderer.h"
#include "audio/AudioSystem.h"
#include "core/Input.h"
#include "core/Window.h"
#include "graphics/Renderer.h"
#include "graphics/TextureLoader.h"
#include "graphics/ModelLoader.h"
#include "scene/BehaviorParameters.h"
#include "scene/Scene.h"

class Application {
public:
    // ==============================
    // Constructor y ejecución
    // ==============================
    Application();
    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;
    // Punto de entrada de la aplicación para iniciar una escena concreta.
    static int launch(char* argv[], const std::string& initialScene);
    void run();

    // ==============================
    // Acceso a los sistemas
    // ==============================
    // Acceso a la configuración global de sombras del renderizador.
    LightingSettings& lightingSettings() { return renderer_.lightingSettings(); }
    TextureLoader& textures() { return textures_; }
    ModelLoader& models() { return models_; }
    Scene& scene() { return *scene_; }
    AudioSystem& audio() { return audio_; }
    UI::FontLoader& fonts() { return fonts_; }
    // Solicitudes diferidas: la primera transición del fotograma prevalece.
    void changeScene(const std::string& name);
    void restartScene();
    void quit() { window_.close(); }
    const std::string& currentSceneName() const { return currentScene_; }
    Input& input() { return *input_; }
    void setActiveCamera(GameObject::ID camera);

    Component& addBehavior(GameObject& object, const std::string& name, const BehaviorParameters& parameters = {});

private:
    // ==============================
    // Estado interno
    // ==============================
    Window window_;
    std::unique_ptr<Input> input_;
    TextureLoader textures_;
    ModelLoader models_{textures_};
    UI::FontLoader fonts_;
    AudioSystem audio_; // debe sobrevivir a Scene y sus AudioSources
    std::unique_ptr<Scene> scene_ = std::make_unique<Scene>();
    Renderer renderer_;
    UI::CanvasRenderer canvasRenderer_;
    std::filesystem::path assets_;
    std::string currentScene_, pendingScene_;
    void applySceneChange();
    GameObject::ID camera_ = 0;
    bool hasRun_ = false;
};