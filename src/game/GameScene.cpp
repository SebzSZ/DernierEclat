#include "components/Camera.h"
#include "components/DirectionalLight.h"
#include "core/Application.h"
#include "game/GameHud.h"
#include "scene/SceneRegistry.h"

namespace {
    void build(Application& app, const std::filesystem::path& assets) {
        auto& scene = app.scene();

        auto* camera = scene.createObject("Camera");
        camera->transform().setPosition({0, 5, 10});
        camera->transform().setRotation(glm::vec3(-25, 0, 0));
        camera->addComponent<Camera>(55, 0.1f, 100);
        app.addBehavior(*camera, "FreeCameraController");
        app.setActiveCamera(camera->id());

        auto* sun = scene.createObject("Sun");
        sun->transform().setRotation(glm::vec3(-55, -30, 0));
        auto& light = sun->addComponent<DirectionalLight>();
        light.intensity = 0.9f;
        light.ambient = 0.22f;

        auto* hud = scene.createObject("Game HUD");
        hud->addComponent<GameHud>(app, assets);
    }

    const SceneRegistration registration("GameScene", build);
}
