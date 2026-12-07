#include <memory>
#include "components/Animator.h"

#include "core/Application.h"
#include "components/Camera.h"
#include "components/DirectionalLight.h"
#include "components/PointLight.h"
#include "components/SpotLight.h"
#include "components/Material.h"
#include "components/MeshRenderer.h"
#include "graphics/Primitives.h"
#include "scene/SceneRegistry.h"

namespace {
    void createModelLightScene(Application& app, const std::filesystem::path& assets) {
        // ==============================
        // Recursos compartidos de la escena
        // ==============================
        auto shader = std::make_shared<ShaderProgram>(assets / "shaders/lit.vert", assets / "shaders/lit.frag");
        auto unlitShader = std::make_shared<ShaderProgram>(assets / "shaders/unlit.vert", assets / "shaders/unlit.frag");
        auto planeMesh = std::make_shared<Mesh>(Primitives::create(PrimitiveType::Plane));
        auto& scene = app.scene();
        app.lightingSettings().resolution = 1024;
        app.lightingSettings().filtered = true;

        // ==============================
        // Luz direccional
        // ==============================
        auto* sun = scene.createObject("Sun");
        sun->transform().setRotation(glm::vec3(-55.0f, -35.0f, 0.0f));
        sun->addComponent<DirectionalLight>();
        sun->getComponent<DirectionalLight>()->intensity = 0.75f;
        sun->getComponent<DirectionalLight>()->ambient = 0.08f;
        sun->getComponent<DirectionalLight>()->shadows.halfExtent = 6.0f;
        sun->getComponent<DirectionalLight>()->shadows.snapToTexels = true;
        app.addBehavior(*sun, "LightController", {{"constantAmbient", 1.0f}, {"compareVolume", 1.0f}});

        // ==============================
        // Luz puntual
        // ==============================
        auto* pointObject = scene.createObject("Point");
        pointObject->transform().setPosition(glm::vec3{0.0f, 1.5f, 4.0f});
        auto& pointLight = pointObject->addComponent<PointLight>();
        pointLight.color = {1.0f, 0.0f, 1.0f};
        pointLight.intensity = 50.0f;
        pointLight.range = 50.0f;

        // ==============================
        // Cámara libre
        // ==============================
        auto* camera = scene.createObject("Camera");
        camera->transform().setPosition({7.0f, 5.0f, 11.0f});
        camera->transform().setRotation(glm::vec3(-20.0f, 32.0f, 0.0f));
        camera->addComponent<Camera>(60.0f, 0.1f, 100.0f);
        app.addBehavior(*camera, "FreeCameraController", {{"referenceViews", 1.0f}});
        app.setActiveCamera(camera->id());

        // ==============================
        // Modelo de Irelia
        // ==============================
        auto ireliaModel = app.models().load(assets / "models/lol_irelia/LoL_Irelia.fbx");
        auto& ireliaObject = ireliaModel->instantiate(scene, "Irelia", shader);
        ireliaObject.transform().setPosition({0, 0, 0});
        ireliaObject.transform().setScale(0.03f);
        // Referencia estática: no iniciar clips si se reemplaza el asset por uno animado.
        if (auto* animator = ireliaObject.getComponent<Animator>()) animator->stop();

        // ==============================
        // Plano del piso
        // ==============================
        auto* plane = scene.createObject("Ground");
        plane->transform().setScale({20.0f, 1.0f, 20.0f});
        plane->addComponent<MeshRenderer>(planeMesh).setCastsShadow(false);
        plane->addComponent<Material>(shader, glm::vec3(1.0f), ShadingModel::BlinnPhong);
    }

    // Registrar la escena
    const SceneRegistration registration("ModelLightScene", createModelLightScene);
}
