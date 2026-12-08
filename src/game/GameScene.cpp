#include "core/Application.h"
#include "components/Camera.h"
#include "components/Collider.h"
#include "components/DirectionalLight.h"
#include "components/Material.h"
#include "components/MeshRenderer.h"
#include "graphics/Primitives.h"
#include "graphics/Terrain.h"
#include <algorithm>
#include "game/GameHud.h"
#include "scene/SceneRegistry.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#ifdef DERNIER_CANVAS_DEBUG_CONTROLS
void attachCanvasDebugControls(Application&, GameObject&, GameHud&, const std::filesystem::path&);

#endif
namespace {
    class FollowCamera final : public Component {
    public:
        explicit FollowCamera(GameObject::ID player) : player_(player) {}
    private:
        void onStart() override { follow(); }
        void onUpdate(float) override { follow(); }
        void follow() {
            const auto* player = object().scene().find(player_);
            if (!player) return;
            const auto target = player->transform().worldPosition() + glm::vec3(0,0.85f,0);
            const auto eye = target + glm::vec3(0,9,7);
            transform().setPosition(eye);
            transform().setRotation(glm::quat_cast(glm::mat3(glm::inverse(glm::lookAt(eye, target, glm::vec3(0,1,0))))));
        }
        GameObject::ID player_;
    };
    // Recursos prestados de CGA, exclusivamente para comprobar esta integración.
    Skybox::Faces provisionalSkybox(const std::filesystem::path& assets) {
        const auto folder = assets / "textures/skybox-provisional";
        return {folder / "blood-valley_ft.tga", folder / "blood-valley_bk.tga",
                folder / "blood-valley_up.tga", folder / "blood-valley_dn.tga",
                folder / "blood-valley_rt.tga", folder / "blood-valley_lf.tga"};
    }

#ifdef DERNIER_SKYBOX_DEBUG_CONTROLS
    class SkyboxChecks final : public Component {
    public:
        SkyboxChecks(Application& app, GameHud& hud, Skybox::Faces faces,
                     GameObject::ID follow, GameObject::ID inspection)
            : app_(app), hud_(hud), faces_(std::move(faces)),
              follow_(follow), inspection_(inspection) {}
    private:
        void onUpdate(float dt) override {
            auto& input = app_.input();
            auto& scene = object().scene();
            if (input.isKeyPressed(GLFW_KEY_F10)) {
                inspecting_ = !inspecting_;
                auto* inspection = scene.find(inspection_);
                inspection->setActive(inspecting_);
                app_.setActiveCamera(inspecting_ ? inspection_ : follow_);
                hud_.showNotice(inspecting_
                    ? u8"Inspección: WASD, Shift y botón derecho + ratón. F10 vuelve."
                    : u8"Cámara de seguimiento.", 5);
            }
            if (input.isKeyPressed(GLFW_KEY_N)) {
                if (scene.skybox()) scene.removeSkybox();
                else { scene.setSkybox(faces_); tinted_ = false; }
                hud_.showNotice(scene.skybox() ? u8"Skybox creada." : u8"Skybox eliminada.");
            }
            if (input.isKeyPressed(GLFW_KEY_M)) {
                scene.setSkybox(faces_);
                tinted_ = false;
                hud_.showNotice(u8"Skybox sustituida; parámetros predeterminados.");
            }
            if (auto* sky = scene.skybox()) {
                if (input.isKeyPressed(GLFW_KEY_B)) sky->enabled = !sky->enabled;
                if (input.isKeyPressed(GLFW_KEY_T)) {
                    tinted_ = !tinted_;
                    sky->color = tinted_ ? glm::vec3(0.6f,0.8f,1.0f) : glm::vec3(1.0f);
                }
                if (input.isKeyDown(GLFW_KEY_Y)) sky->rotation.y += 30.0f * dt;
                const float axis = static_cast<float>(input.isKeyDown(GLFW_KEY_EQUAL)) -
                                   static_cast<float>(input.isKeyDown(GLFW_KEY_MINUS));
                sky->intensity = std::clamp(sky->intensity + axis * dt, 0.0f, 3.0f);
            }
            if (input.isKeyPressed(GLFW_KEY_H))
                hud_.showNotice(u8"F10 cámara | B activar | T tinte | Y girar | -/= intensidad | N quitar/crear | M sustituir", 8);
        }
        Application& app_;
        GameHud& hud_;
        Skybox::Faces faces_;
        GameObject::ID follow_, inspection_;
        bool inspecting_ = false, tinted_ = false;
    };
#endif

    void build(Application& app, const std::filesystem::path& assets) {
        auto& scene = app.scene();
        scene.setSkybox(provisionalSkybox(assets));
        auto shader = std::make_shared<ShaderProgram>(assets / "shaders/lit.vert", assets / "shaders/lit.frag");
        auto cube = std::make_shared<Mesh>(Primitives::create(PrimitiveType::Cube));
        Terrain::create(scene, "Terreno provisional", {24,24}, Terrain::shader(assets),
                        Terrain::provisionalSurface(app, assets), {12,12});
        const auto box = [&](const char* name, glm::vec3 p, glm::vec3 size, float yaw = 0) {
            auto* object = scene.createObject(name);
            object->transform().setPosition(p);
            object->transform().setScale(size);
            object->transform().setRotation(glm::vec3(0,yaw,0));
            object->addComponent<MeshRenderer>(cube);
            object->addComponent<Material>(shader, glm::vec3(0.45f,0.52f,0.58f), ShadingModel::BlinnPhong);
            object->addComponent<Collider>(yaw == 0 ? ColliderType::AABB : ColliderType::OBB, GeometryScope::Self);
        };
        box("Norte", {0,1.2f,-12}, {24,2.4f,0.5f});
        box("Sur", {0,1.2f,12}, {24,2.4f,0.5f});
        box("Oeste", {-12,1.2f,0}, {0.5f,2.4f,24});
        box("Este", {12,1.2f,0}, {0.5f,2.4f,24});
        box("Obstáculo AABB", {-3,1.2f,-1}, {3,2.4f,3});
        box("Obstáculo OBB", {4,1.2f,-3}, {1.5f,2.4f,4}, 30);
        auto model = app.models().load(assets / "models/character/IreliaRigAnimations.fbx");
        auto& player = model->instantiate(scene, "Player", shader);
        player.transform().setPosition({0,0,6});
        player.transform().setScale(0.01f);
        player.addComponent<Collider>(ColliderType::OBB);
        app.addBehavior(player, "AnimatedCharacterController",
                        {{"speed",3}, {"idleClip",0}, {"moveClip",1}, {"yawOffset",180}});
        auto* sun = scene.createObject("Sol");
        sun->transform().setRotation(glm::vec3(-55,-30,0));
        auto& light = sun->addComponent<DirectionalLight>();
        light.intensity = 0.9f; light.ambient = 0.22f;
        light.shadows.halfExtent = 20; light.shadows.distance = 40; light.shadows.farPlane = 90;
        auto* camera = scene.createObject("Cámara de seguimiento");
        camera->addComponent<Camera>(55,0.1f,100);
        camera->addComponent<FollowCamera>(player.id());
        app.setActiveCamera(camera->id());
#ifdef DERNIER_SKYBOX_DEBUG_CONTROLS
        // Cámara alternativa en la misma escena; reutiliza el comportamiento existente.
        auto* inspection = scene.createObject("Inspeccion de Skybox");
        inspection->transform().setPosition({0,5,16});
        inspection->addComponent<Camera>(55,0.1f,100);
        app.addBehavior(*inspection, "FreeCameraController", {{"speed",8}, {"referenceViews",0}});
        inspection->setActive(false);
        auto* glass = scene.createObject("Transparencia provisional Skybox");
        glass->transform().setPosition({0,3,0});
        glass->transform().setScale({3,4,0.2f});
        glass->addComponent<MeshRenderer>(cube);
        auto& glassMaterial = glass->addComponent<Material>(
            shader, glm::vec3(0.6f,0.85f,1.0f), ShadingModel::BlinnPhong);
        glassMaterial.setAlphaMode(AlphaMode::Blend);
        glassMaterial.setOpacity(0.35f);
#endif
        auto* hudOwner = scene.createObject("Game HUD");
        auto& hud = hudOwner->addComponent<GameHud>(app, assets, GameAssets::InitialHealth);
        hud.showNotice(u8"Flechas para moverte. Busca los cinco fragmentos.", 4);
#ifdef DERNIER_SKYBOX_DEBUG_CONTROLS
        hudOwner->addComponent<SkyboxChecks>(app, hud, provisionalSkybox(assets),
                                           camera->id(), inspection->id());
        hud.showNotice(u8"Skybox provisional: F10 inspeccionar, H ver controles.", 8);
#endif
    #ifdef DERNIER_CANVAS_DEBUG_CONTROLS
        attachCanvasDebugControls(app, *hudOwner, hud, assets);
    #endif
    }
    const SceneRegistration registration("GameScene", build);
}
