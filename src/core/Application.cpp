#include <cstdlib>
#include <algorithm>
#include <chrono>
#include <stdexcept>
#include <thread>
#include <utility>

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
// Arranque y conexión de los sistemas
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
        // Application ya creó la ventana y activó su contexto. Ahora pueden
        // construirse los recursos gráficos del renderer y de la escena.
        app.textures_.setMissingPath(assets / "textures/missing.png");
        app.renderer_.initialize(assets);
        app.canvasRenderer_.initialize(assets);
        app.assets_ = assets;
        app.changeScene(initialScene);
        app.applySceneChange();
        app.run();
    } catch (const std::exception& e) {
        Console::error("Aplicación", e.what());
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

Component& Application::addBehavior(GameObject& object, const std::string& name, const BehaviorParameters& parameters) {
    if (&object.scene() != scene_.get())
        throw std::invalid_argument("[Application] El objeto pertenece a otra escena.");
    BehaviorContext context{*input_, renderer_.lightingSettings(), *this};
    auto component = BehaviorRegistry::create(name, context, parameters);
    return object.addComponent(std::move(component));
}

Application::Application() : window_(1920, 1080, "Dernier Éclat", true) {
    // Inicializa GLFW y crea el contexto OpenGL antes de usar la entrada
    window_.initialize();

    // El sistema de entrada necesita el identificador de la ventana de GLFW
    input_ = std::make_unique<Input>(window_.getHandle());
    audio_.initialize();
}

// La cámara se identifica por ID para resolverla de nuevo tras actualizar la escena.
void Application::setActiveCamera(GameObject::ID camera) {
    auto* object = scene_->find(camera);
    if (!object || !object->getComponent<Camera>())
        throw std::invalid_argument("[Application] El objeto debe pertenecer a la escena y tener Camera.");
    camera_ = camera;
}

// ==============================
// Ciclo principal
// ==============================
void Application::changeScene(const std::string& name) {
    if (!SceneRegistry::contains(name))
        throw std::invalid_argument("[Application] No existe la escena: " + name);
    if (pendingScene_.empty()) pendingScene_ = name;
}
void Application::restartScene() { changeScene(currentScene_); }
void Application::applySceneChange() {
    const auto next = std::exchange(pendingScene_, {});
    // Fuera de update/callbacks y con contexto OpenGL vigente.
    camera_ = 0;
    scene_.reset();
    renderer_.lightingSettings() = LightingSettings{};
    scene_ = std::make_unique<Scene>();
    currentScene_ = next;
    SceneRegistry::build(currentScene_, *this, assets_);
}

void Application::run() {
    // Cada instancia permite una sola llamada a run(), incluso si el ciclo anterior terminó.
    if (hasRun_)
        throw std::runtime_error("[Application] La aplicación ya se está ejecutando.");

    hasRun_ = true;

    // Reloj estable para medir el tiempo transcurrido entre fotogramas
    using Clock = std::chrono::steady_clock;
    auto previous = Clock::now();

    while (!window_.shouldClose()) {
        const auto now = Clock::now();

        // Limita el paso a 100 ms para evitar saltos tras una pausa.
        // El tiempo que excede ese límite no se recupera mediante subpasos.
        const float deltaTime = std::min(
            std::chrono::duration<float>(now - previous).count(), 0.1f
        );
        previous = now;

        // Procesa eventos y actualiza el estado de teclado antes de comprobar acciones
        window_.pollEvents();
        input_->update();

        if (input_->isKeyPressed(GLFW_KEY_ESCAPE))
            window_.close();
        if (window_.shouldClose())
            break;
        if (input_->isKeyPressed(GLFW_KEY_F12))
            renderer_.toggleCollisionDebug();

        // Sin píxeles se omiten actualización y renderizado. La espera evita un bucle
        // ocupado y reiniciar el reloj impide acumular esta pausa en el siguiente paso.
        if (window_.getBufferWidth() == 0 || window_.getBufferHeight() == 0) {
            input_->finishFrame();
            glfwWaitEventsTimeout(0.05);
            previous = Clock::now();
            continue;
        }

        // Los comportamientos consumen la entrada y solicitan captura del cursor.
        // finishFrame() aplica esas solicitudes después de actualizar la escena.
        scene_->update(deltaTime);
        input_->finishFrame();
        if (window_.shouldClose()) break;
        if (!pendingScene_.empty()) {
            applySceneChange();
            previous = Clock::now();
            continue; // la escena nueva recibe onStart antes de su primer render
        }
        // Resuelve de nuevo el ID: un comportamiento puede haber solicitado
        // la destrucción de la cámara durante la actualización.
        auto* cameraObject = scene_->find(camera_);
        auto* camera = cameraObject ? cameraObject->getComponent<Camera>() : nullptr;
        if (camera_ && (!camera || !camera->isEnabled() || !cameraObject->isActiveInHierarchy()))
            throw std::logic_error("[Application] No hay una cámara activa disponible.");

        // Cámara y fuentes usan las transformaciones finales de este fotograma.
        audio_.update(*scene_, camera);

        const int width = window_.getBufferWidth(), height = window_.getBufferHeight();
        glViewport(0, 0, width, height);
        window_.clear(0, 0, 0, 1); // bandas negras fuera del área 16:9
        const auto view = UI::Viewport::fit(width, height);
        if (camera)
            renderer_.render(*scene_, *camera, view.width, view.height, view.x, view.y);
        canvasRenderer_.render(scene_->canvas(), width, height);
        window_.swapBuffers();
        // VSync no limita a 60 en monitores de 120/144 Hz; este límite sí.
        std::this_thread::sleep_until(now + std::chrono::duration_cast<Clock::duration>(
            std::chrono::duration<double>(1.0 / 60.0)));
    }
}
