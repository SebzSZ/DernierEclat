#include <algorithm>
#include <array>
#include <iostream>
#include <memory>
#include <string>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#include "collision/CollisionSystem.h"
#include "components/Camera.h"
#include "components/Collider.h"
#include "components/DirectionalLight.h"
#include "components/Material.h"
#include "components/MeshRenderer.h"
#include "core/Application.h"
#include "core/Input.h"
#include "graphics/Primitives.h"
#include "scene/Component.h"
#include "scene/GameObject.h"
#include "scene/SceneRegistry.h"

std::unique_ptr<Component> createCollectibleComponent(GameObject::ID player);

namespace {
    // Estos controles pertenecen exclusivamente a esta escena.
    class ColliderSelection final : public Component {
    public:
        ColliderSelection(Input& input, GameObject::ID player) : input_(input), player_(player) {}
    private:
        void onUpdate(float) override {
            if (!input_.isFocused()) return;
            const std::array<int, 3> keys{GLFW_KEY_1, GLFW_KEY_2, GLFW_KEY_3};
            const std::array<ColliderType, 3> types{ColliderType::AABB, ColliderType::SBB, ColliderType::OBB};
            const std::array<const char*, 3> names{"AABB", "SBB", "OBB"};
            auto* player = object().scene().find(player_);
            if (!player) return;
            auto& collider = *player->getComponent<Collider>();
            for (std::size_t i = 0; i < keys.size(); ++i) {
                if (!input_.isKeyPressed(keys[i])) continue;
                if (collider.type() == types[i]) return;
                auto& system = object().scene().collisions();
                const auto preview = collider.previewAutomatic(types[i], collider.scope());
                const auto hits = system.contacts(system.snapshot(), player_, preview, CollisionFilter::Solids);
                const bool penetrating = std::any_of(hits.begin(), hits.end(), [](const auto& hit) {
                    return hit.contact.state == ContactState::Penetrating;
                });
                if (penetrating) {
                    std::cout << "[CollisionScene] " << names[i] << " rechazado: penetraria un solido.\n";
                } else {
                    collider.setAutomatic(types[i], collider.scope());
                    collider.prepare();
                    // El cambio ya es real: registra posibles triggers del nuevo volumen.
                    system.recordAcceptedPose(system.snapshot(), player_);
                    std::cout << "[CollisionScene] Collider del jugador: " << names[i] << '\n';
                }
                return;
            }
        }
        Input& input_;
        GameObject::ID player_;
    };

    class FollowCamera final : public Component {
    public:
        explicit FollowCamera(GameObject::ID player) : player_(player) {}
    private:
        void onStart() override { follow(); }
        void onUpdate(float) override { follow(); }
        void follow() {
            const auto* player = object().scene().find(player_);
            if (!player) return;
            const auto target = player->transform().worldPosition() + glm::vec3(0, 0.85f, 0);
            const auto eye = target + glm::vec3(0, 9, 7);
            transform().setPosition(eye);
            transform().setRotation(glm::quat_cast(glm::mat3(glm::inverse(
                glm::lookAt(eye, target, glm::vec3(0, 1, 0))))));
        }
        GameObject::ID player_;
    };

    void build(Application& app, const std::filesystem::path& assets) {
        auto& scene = app.scene();
        auto shader = std::make_shared<ShaderProgram>(assets / "shaders/lit.vert", assets / "shaders/lit.frag");
        auto cube = std::make_shared<Mesh>(Primitives::create(PrimitiveType::Cube));
        auto sphere = std::make_shared<Mesh>(Primitives::create(PrimitiveType::Sphere));
        auto plane = std::make_shared<Mesh>(Primitives::create(PrimitiveType::Plane));

        const auto visible = [&](const std::string& name, const std::shared_ptr<Mesh>& mesh,
                                 glm::vec3 position, glm::vec3 scale, glm::vec3 color) {
            auto* object = scene.createObject(name);
            object->transform().setPosition(position);
            object->transform().setScale(scale);
            object->addComponent<MeshRenderer>(mesh);
            object->addComponent<Material>(shader, color, ShadingModel::BlinnPhong).setSpecular(0.18f, 24);
            return object;
        };
        const auto box = [&](const char* name, glm::vec3 position, glm::vec3 dimensions,
                             glm::vec3 color, float yaw = 0.0f) {
            auto* object = visible(name, cube, position, dimensions, color);
            object->transform().setRotation(glm::vec3(0, yaw, 0));
            object->addComponent<Collider>(yaw == 0.0f ? ColliderType::AABB : ColliderType::OBB,
                                           GeometryScope::Self);
            return object;
        };

        constexpr float lane = 3.5f;
        constexpr float height = 2.4f;
        const glm::vec3 stone(0.46f, 0.57f, 0.62f), blue(0.24f, 0.49f, 0.68f);
        const glm::vec3 terracotta(0.78f, 0.40f, 0.27f);
        visible("Suelo visual", plane, {0, 0, 0}, {36, 1, 33}, {0.28f, 0.34f, 0.32f});
        // Bandas visuales: no participan en colisiones ni modifican la altura.
        visible("Entrada", plane, {0, 0.002f, 10}, {5, 1, 8}, {0.42f, 0.45f, 0.36f});
        visible("Pasillo oeste", plane, {-1.5f * lane, 0.002f, -1.5f},
                {2.9f, 1, 11}, {0.42f, 0.45f, 0.36f});
        box("Muro norte", {0, height / 2, -4.5f * lane}, {10 * lane, height, 0.6f}, stone);
        box("Muro sur", {0, height / 2, 4.5f * lane}, {10 * lane, height, 0.6f}, stone);
        box("Muro oeste", {-5 * lane, height / 2, 0}, {0.6f, height, 9 * lane}, stone);
        box("Muro este", {5 * lane, height / 2, 0}, {0.6f, height, 9 * lane}, stone);
        box("Pasillo exterior", {-2 * lane, height / 2, -0.5f * lane}, {0.6f, height, 3 * lane}, blue);
        box("Pasillo interior", {-lane, height / 2, 0}, {0.6f, height, 2 * lane}, blue);
        box("Esquina norte", {-2 * lane, height / 2, -2 * lane}, {2 * lane, height, 0.6f}, blue);
        box("Bloque central AABB", {0, height / 2, -0.3f * lane}, {0.8f * lane, height, 0.8f * lane}, stone);
        box("Bloque norte AABB", {0.3f * lane, height / 2, -2.7f * lane}, {lane, height, 0.7f * lane}, stone);
        box("Pared oblicua OBB", {1.7f * lane, height / 2, 0}, {0.7f, height, 2 * lane}, terracotta, 35);
        box("Obstaculo girado OBB", {-3.3f * lane, height / 2, -2.6f * lane},
            {0.8f * lane, height, 1.2f * lane}, terracotta, -25);

        const auto solidSphere = [&](const char* name, glm::vec2 xz, float radius) {
            auto* object = visible(name, sphere, {xz.x, radius, xz.y}, glm::vec3(2 * radius),
                                   {0.42f, 0.65f, 0.60f});
            object->addComponent<Collider>(ColliderType::SBB, GeometryScope::Self);
        };
        solidSphere("Esfera este", {2.4f * lane, 1.8f * lane}, 1.2f);
        solidSphere("Esfera oeste", {-3.2f * lane, 2 * lane}, 1.05f);
        solidSphere("Esfera norte", {1.7f * lane, -2.0f * lane}, 0.95f);

        // El objeto de controles precede al jugador: cambia el tipo antes de moverlo.
        auto* controls = scene.createObject("CollisionScene controles");
        auto model = app.models().load(assets / "models/character/IreliaRigAnimations.fbx");
        auto& player = model->instantiate(scene, "Irelia Player", shader);
        player.transform().setPosition({0, 0, 3.5f * lane});
        player.transform().setScale(0.01f);
        player.addComponent<Collider>(ColliderType::OBB);
        app.addBehavior(player, "AnimatedCharacterController",
                        {{"speed", 3}, {"idleClip", 0}, {"moveClip", 1}, {"yawOffset", 180}});
        controls->addComponent<ColliderSelection>(app.input(), player.id());

        const std::array<glm::vec2, 8> pickups{{
            {0, 3 * lane}, {lane, 2.5f * lane}, {3 * lane, 0.5f * lane},
            {-1.5f * lane, 0.6f * lane}, {-1.5f * lane, -1.3f * lane},
            {0.2f * lane, -3.7f * lane}, {-3.3f * lane, 0}, {3.4f * lane, -2.8f * lane}
        }};
        for (std::size_t i = 0; i < pickups.size(); ++i) {
            auto* object = visible("Esfera recolectable " + std::to_string(i + 1), sphere,
                {pickups[i].x, 0.85f, pickups[i].y}, glm::vec3(0.65f), {1.0f, 0.79f, 0.19f});
            object->addComponent<Collider>(ColliderType::SBB, GeometryScope::Self).setTrigger(true);
            object->addComponent(createCollectibleComponent(player.id()));
        }

        auto* sun = scene.createObject("Sol");
        sun->transform().setRotation(glm::vec3(-55, -30, 0));
        auto& light = sun->addComponent<DirectionalLight>();
        light.intensity = 0.9f;
        light.ambient = 0.22f;
        light.shadows.halfExtent = 25;
        light.shadows.distance = 40;
        light.shadows.farPlane = 90;
        auto* camera = scene.createObject("Camara de seguimiento");
        camera->addComponent<Camera>(55, 0.1f, 100);
        camera->addComponent<FollowCamera>(player.id());
        app.setActiveCamera(camera->id());
        std::cout << "\nCollisionScene: flechas = mover Irelia; 1 = AABB; 2 = SBB; 3 = OBB;\n"
                  << "F12 = colliders. Esferas doradas = recolectables; verdes = solidos.\n";
    }

    const SceneRegistration registration("CollisionScene", build);
}
