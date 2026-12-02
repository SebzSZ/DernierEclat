#include <memory>

#include "core/Application.h"
#include "core/Console.h"
#include "components/Camera.h"
#include "components/DirectionalLight.h"
#include "components/Material.h"
#include "components/MeshRenderer.h"
#include "graphics/Primitives.h"
#include "scene/SceneRegistry.h"

namespace {
    // ==============================
    // Recursos compartidos de la escena
    // ==============================
    void createLightingScene(Application& app, const std::filesystem::path& assets) {
        auto shader = std::make_shared<ShaderProgram>(assets / "shaders/lit.vert", assets / "shaders/lit.frag");
        auto cubeMesh = std::make_shared<Mesh>(Primitives::create(PrimitiveType::Cube));
        auto sphereMesh = std::make_shared<Mesh>(Primitives::create(PrimitiveType::Sphere));
        auto planeMesh = std::make_shared<Mesh>(Primitives::create(PrimitiveType::Plane));
        auto& scene = app.scene();
        auto surface = app.textures().load(assets / "textures/surface.png");
        auto ground = app.textures().load(assets / "textures/ground.png");

        // ==============================
        // Luz direccional y control manual
        // ==============================
        auto* sun = scene.createObject("Sun");
        sun->transform().setRotation(glm::vec3(-55.0f, -35.0f, 0.0f));
        sun->addComponent<DirectionalLight>();
        app.addBehavior(*sun, "LightingControls");

        // ==============================
        // Cámara libre en perspectiva
        // ==============================
        auto* camera = scene.createObject("Camera");
        camera->transform().setPosition({7.0f, 5.0f, 11.0f});
        camera->transform().setRotation(glm::vec3(-20.0f, 32.0f, 0.0f));
        camera->addComponent<Camera>(60.0f, 0.1f, 100.0f);
        app.addBehavior(*camera, "FreeCamera");
        app.setActiveCamera(camera->id());

        // ==============================
        // Cubo móvil y órbita heredada
        // ==============================
        auto* movingCube = scene.createObject("MovingCube");
        movingCube->transform().setPosition({-2.0f, 0.5f, 0.0f});
        movingCube->addComponent<MeshRenderer>(cubeMesh);
        auto& matte = movingCube->addComponent<Material>(shader, glm::vec3(1.0f), ShadingModel::BlinnPhong);
        matte.setTexture(surface);
        matte.setSpecular(0.02f, 8.0f);
        app.addBehavior(*movingCube, "Move");

        auto* pivot = scene.createObject("OrbitPivot");
        pivot->setParent(movingCube);
        pivot->transform().setPosition({0.0f, 1.0f, 0.0f});
        app.addBehavior(*pivot, "Orbit");

        auto* sphere = scene.createObject("OrbitingSphere");
        sphere->setParent(pivot);
        sphere->transform().setPosition({2.5f, 0.0f, 0.0f});
        sphere->transform().setScale(glm::vec3(0.8f));
        sphere->addComponent<MeshRenderer>(sphereMesh);
        auto& polished = sphere->addComponent<Material>(shader, glm::vec3(1.0f, 0.6f, 0.12f), ShadingModel::BlinnPhong);
        polished.setSpecular(0.9f, 96.0f);

        // ==============================
        // Cubo con rotación local
        // ==============================
        auto* rotatingCube = scene.createObject("RotatingCube");
        rotatingCube->transform().setPosition({2.5f, 0.75f, 0.0f});
        rotatingCube->transform().setScale(glm::vec3(1.5f));
        rotatingCube->addComponent<MeshRenderer>(cubeMesh);
        auto& glossy = rotatingCube->addComponent<Material>(shader, glm::vec3(1.0f), ShadingModel::BlinnPhong);
        glossy.setTexture(surface);
        glossy.setSpecular(0.8f, 64.0f);
        app.addBehavior(*rotatingCube, "Rotation");

        // ==============================
        // Cubo sin iluminación
        // ==============================
        auto unlitShader = std::make_shared<ShaderProgram>(assets / "shaders/unlit.vert", assets / "shaders/unlit.frag");

        auto* unlitCube = scene.createObject("UnlitCube");
        unlitCube->transform().setPosition({-2.0f, 0.5f, 4.0f});
        unlitCube->addComponent<MeshRenderer>(cubeMesh);
        unlitCube->addComponent<Material>(unlitShader, glm::vec3(0.2f, 0.8f, 1.0f), ShadingModel::Unlit);

        // ==============================
        // Cubo iluminado que no proyecta sombras
        // ==============================
        auto* noShadowCube = scene.createObject("NoShadowCube");
        noShadowCube->transform().setPosition({2.5f, 0.5f, 4.0f});
        noShadowCube->addComponent<MeshRenderer>(cubeMesh).setCastsShadow(false);
        noShadowCube->addComponent<Material>(shader, glm::vec3(0.4f, 1.0f, 0.3f), ShadingModel::BlinnPhong);

        // ==============================
        // Plano de referencia
        // ==============================
        auto* plane = scene.createObject("Ground");
        plane->transform().setScale({20.0f, 1.0f, 20.0f});
        plane->addComponent<MeshRenderer>(planeMesh).setCastsShadow(false);
        auto& floor = plane->addComponent<Material>(shader, glm::vec3(1.0f), ShadingModel::BlinnPhong);
        floor.setTexture(ground);
        floor.setTiling({10.0f, 10.0f});
        floor.setSpecular(0.0f, 8.0f);

        // ==============================
        // Instrucciones
        // ==============================
        Console::begin("ESCENA: ILUMINACIÓN Y TEXTURAS", "S");
        Console::group("Cubo mate - movimiento");
        Console::field("Flechas arriba/abajo", "Mover en -Z / +Z del escenario");
        Console::field("Flechas izq./der.", "Mover en -X / +X del escenario");
        Console::field("Q / E", "Subir / bajar");

        Console::group("Cubo brillante - rotación");
        Console::field("I / K", "Girar en sentido positivo / negativo de X");
        Console::field("J / L", "Girar en sentido positivo / negativo de Y");
        Console::field("U / O", "Girar en sentido positivo / negativo de Z");

        Console::group("Luz y sombras");
        Console::field("Z / X", "Disminuir / aumentar el giro horizontal");
        Console::field("C / V", "Inclinar los rayos hacia abajo / horizonte");
        Console::field("1 / 2 / 3 / 4", "Mapa de 256 / 512 / 1024 / 2048 px por lado");
        Console::field("B", "Alternar sombras sin filtro / PCF 3x3");
        Console::field("H", "Mostrar el estado actual de luz y sombras");
        Console::end();
    }

    // ==============================
    // Registro del montaje inicial
    // ==============================
    const SceneRegistration registration("LightingScene", createLightingScene);
}
