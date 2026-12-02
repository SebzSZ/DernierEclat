#include <cstdlib>
#include <algorithm>
#include <chrono>
#include <stdexcept>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "components/Camera.h"
#include "core/Application.h"
#include "core/Console.h"
#include "core/Paths.h"
#include "scene/BehaviorRegistry.h"
#include "scene/SceneRegistry.h"

// ==============================
// Arranque y errores de la aplicación
// ==============================
int Application::launch(char* argv[], const std::string& initialScene) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    try {
        // Los duplicados se diagnostican aquí, no dentro de constructores estáticos.
        BehaviorRegistry::validate();
        SceneRegistry::validate();

        const auto assets = Paths::executableDirectory(argv[0]) / "assets";
        Application app;
        app.renderer_.initialize(assets);
        SceneRegistry::build(initialScene, app, assets);
        Console::begin("REGISTRO DE EJECUCIÓN", "R");
        app.run();
    } catch (const std::exception& e) {
        Console::error("Aplicación", e.what());
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

// ==============================
// Construcción de un componente personalizado
// ==============================
Component& Application::addBehavior(GameObject& object, const std::string& name,
                                    const BehaviorParameters& parameters) {
    if (&object.scene() != &scene_)
        throw std::invalid_argument("[Application] El objeto pertenece a otra escena.");
    BehaviorContext context{*input_};
    auto component = BehaviorRegistry::create(name, context, parameters);
    return object.addComponent(std::move(component));
}

// ==============================
// Constructor
// ==============================
Application::Application() : window_(800, 600, "Dernier Éclat") {
    // Inicializa GLFW y crea el contexto OpenGL antes de usar la entrada
    window_.initialize();

    // El sistema de entrada necesita el identificador de la ventana de GLFW
    input_ = std::make_unique<Input>(window_.getHandle());
}

// ==============================
// Selección de la cámara activa
// ==============================
void Application::setActiveCamera(GameObject::ID camera) {
    auto* object = scene_.find(camera);
    if (!object || !object->getComponent<Camera>())
        throw std::invalid_argument("[Application] El objeto debe pertenecer a la escena y tener Camera.");
    camera_ = camera;
}

// ==============================
// Ciclo principal
// ==============================
void Application::run() {
    // Evita ejecutar dos ciclos sobre la misma instancia de Application
    if (hasRun_)
        throw std::runtime_error("[Application] La aplicación ya se está ejecutando.");

    hasRun_ = true;

    // Reloj estable para medir el tiempo transcurrido entre fotogramas
    using Clock = std::chrono::steady_clock;
    auto previous = Clock::now();

    while (!window_.shouldClose()) {
        const auto now = Clock::now();

        // Limita el incremento de tiempo para evitar saltos grandes después de pausas
        const float deltaTime = std::min(
            std::chrono::duration<float>(now - previous).count(), 0.1f
        );
        previous = now;

        // Procesa eventos y actualiza el estado de teclado antes de comprobar acciones
        window_.pollEvents();
        input_->update();

        // Escape cerrará la ventana y terminará el ciclo principal
        if (input_->isKeyPressed(GLFW_KEY_ESCAPE))
            window_.close();
        if (window_.shouldClose())
            break;

        // Cuando la ventana está minimizada no hay píxeles que renderizar
        if (window_.getBufferWidth() == 0 || window_.getBufferHeight() == 0) {
            input_->finishFrame();
            glfwWaitEventsTimeout(0.05);
            previous = Clock::now();
            continue;
        }

        // Actualiza los componentes de la única escena activa
        scene_.update(deltaTime);
        input_->finishFrame();
        auto* cameraObject = scene_.find(camera_);
        auto* camera = cameraObject ? cameraObject->getComponent<Camera>() : nullptr;
        if (!camera || !camera->isEnabled() || !cameraObject->isActiveInHierarchy())
            throw std::logic_error("[Application] No hay una cámara activa disponible.");

        // Limpia el framebuffer con el color base y presenta el resultado
        window_.clear(0.0157f, 0.0392f, 0.1216f, 1.0000f);
        renderer_.render(scene_, *camera, window_.getBufferWidth(), window_.getBufferHeight());
        window_.swapBuffers();
    }
}
