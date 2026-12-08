#include "core/Application.h"
#include "components/Camera.h"
#include "components/Collider.h"
#include "components/DirectionalLight.h"
#include "components/Material.h"
#include "components/MeshRenderer.h"
#include "graphics/Primitives.h"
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
    void build(Application& app, const std::filesystem::path& assets) {
        auto& scene = app.scene();
        auto shader = std::make_shared<ShaderProgram>(assets / "shaders/lit.vert", assets / "shaders/lit.frag");
        auto plane = std::make_shared<Mesh>(Primitives::create(PrimitiveType::Plane));
        auto cube = std::make_shared<Mesh>(Primitives::create(PrimitiveType::Cube));
        auto* floor = scene.createObject("Suelo provisional");
        floor->transform().setScale({24,1,24});
        floor->addComponent<MeshRenderer>(plane);
        floor->addComponent<Material>(shader, glm::vec3(0.24f,0.30f,0.29f), ShadingModel::BlinnPhong);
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
        auto* hudOwner = scene.createObject("Game HUD");
        auto& hud = hudOwner->addComponent<GameHud>(app, assets, GameAssets::InitialHealth);
        hud.showNotice(u8"Flechas para moverte. Busca los cinco fragmentos.", 4);
    #ifdef DERNIER_CANVAS_DEBUG_CONTROLS
        attachCanvasDebugControls(app, *hudOwner, hud, assets);
    #endif
    }
    const SceneRegistration registration("GameScene", build);
}
