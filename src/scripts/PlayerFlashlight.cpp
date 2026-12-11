#include <algorithm>
#include <cmath>
#include <type_traits>
#include <variant>
#include <glm/gtc/quaternion.hpp>

#include "components/Collider.h"
#include "components/SpotLight.h"
#include "core/Application.h"
#include "game/LabyrinthConfig.h"

namespace {
    namespace Config = LabyrinthConfig;
    using ID = GameObject::ID;

    // Posición y alcance de la linterna en unidades mundiales.
    constexpr float Height = 1.10f * Config::WorldScale;
    constexpr float ForwardOffset = 0.45f * Config::WorldScale;
    constexpr float Range = 8.0f * Config::WorldScale;

    // Pruebas de intersección del haz con volúmenes de colisión.
    bool hitsBox(glm::vec3 start, glm::vec3 delta, glm::vec3 lo, glm::vec3 hi) {
        float enter = 0.0f, exit = 1.0f;
        for (int i = 0; i < 3; ++i) {
            if (std::abs(delta[i]) < 1e-6f) {
                if (start[i] < lo[i] || start[i] > hi[i])
                    return false;
                continue;
            }
            float a = (lo[i] - start[i]) / delta[i];
            float b = (hi[i] - start[i]) / delta[i];
            if (a > b)
                std::swap(a, b);
            enter = std::max(enter, a);
            exit = std::min(exit, b);
            if (enter > exit)
                return false;
        }
        return true;
    }

    bool hitsVolume(glm::vec3 start, glm::vec3 end, const WorldVolume& volume) {
        const auto delta = end - start;
        return std::visit(
            [&](const auto& shape) {
                using T = std::decay_t<decltype(shape)>;
                if constexpr (std::is_same_v<T, AABB>) {
                    return hitsBox(start, delta, shape.min, shape.max);
                } else if constexpr (std::is_same_v<T, OBB>) {
                    const auto inverse = glm::conjugate(shape.orientation);
                    return hitsBox(inverse * (start - shape.center), inverse * delta, -shape.halfExtents,
                                   shape.halfExtents);
                } else {
                    const float lengthSquared = glm::dot(delta, delta);
                    const float t =
                        lengthSquared > 1e-12f
                            ? std::clamp(glm::dot(shape.center - start, delta) / lengthSquared, 0.0f, 1.0f)
                            : 0.0f;
                    const auto difference = start + delta * t - shape.center;
                    return glm::dot(difference, difference) <= shape.radius * shape.radius;
                }
            },
            volume);
    }

    // Visibilidad del objetivo entre obstáculos sólidos.
    bool unobstructed(Scene& scene, glm::vec3 start, glm::vec3 end, ID player, ID enemy) {
        for (const auto& entry : scene.objects()) {
            if (entry->id() == player || entry->id() == enemy || entry->isPendingDestroy() ||
                !entry->isActiveInHierarchy())
                continue;
            const auto* collider = entry->getComponent<Collider>();
            if (!collider || !collider->isEnabled() || collider->isTrigger())
                continue;
            if (hitsVolume(start, end, collider->worldVolume()))
                return false;
        }
        return true;
    }

    glm::vec3 center(const WorldVolume& volume) {
        return std::visit(
            [](const auto& shape) -> glm::vec3 {
                if constexpr (std::is_same_v<std::decay_t<decltype(shape)>, AABB>)
                    return (shape.min + shape.max) * 0.5f;
                else
                    return shape.center;
            },
            volume);
    }

    class PlayerFlashlight final : public Component {
    public:
        PlayerFlashlight(Input& input, ID player, ID camera, ID enemy)
            : input_(input), player_(player), camera_(camera), enemy_(enemy) {}

    private:
        void onUpdate(float) override {
            auto& scene = object().scene();
            auto* player = scene.find(player_);
            auto* camera = scene.find(camera_);
            auto* light = object().getComponent<SpotLight>();
            if (!player || !camera || !light)
                return;

            // Encendido y apagado de la linterna.
            if (input_.isKeyPressed(GLFW_KEY_Q) ||
                input_.isGamepadButtonPressed(GLFW_GAMEPAD_BUTTON_Y))
                light->setEnabled(!light->isEnabled());
            if (!light->isEnabled())
                return;

            // Seguimiento de la cámara y ajuste del origen del haz.
            const auto rotation = camera->transform().rotation();
            auto forward = rotation * glm::vec3(0, 0, -1);
            const auto base = player->transform().worldPosition() + glm::vec3(0, Height, 0);
            auto horizontal = glm::vec3(forward.x, 0, forward.z);
            auto origin = base;
            if (glm::dot(horizontal, horizontal) > 1e-8f) {
                const auto candidate = base + glm::normalize(horizontal) * ForwardOffset;
                if (unobstructed(scene, base, candidate, player_, enemy_))
                    origin = candidate;
            }
            transform().setPosition(origin);
            transform().setRotation(rotation);
        }

        Input& input_;
        ID player_, camera_, enemy_;
    };
}

// Creación y configuración del spotlight.
GameObject::ID createPlayerFlashlight(Application& app, GameObject::ID player, GameObject::ID camera,
                                      GameObject::ID enemy) {
    auto* lamp = app.scene().createObject("Player Flashlight");
    auto& light = lamp->addComponent<SpotLight>();
    light.color = {0.18f, 0.48f, 1.0f};
    light.intensity = 12.0f * Config::WorldScale * Config::WorldScale;
    light.range = Range;
    light.innerAngle = 14.0f;
    light.outerAngle = 24.0f;
    light.shadows.enabled = true;
    light.shadows.nearPlane = 0.10f * Config::WorldScale;
    light.shadows.minimumBias = 0.005f * Config::WorldScale;
    light.setEnabled(false);
    lamp->addComponent<PlayerFlashlight>(app.input(), player, camera, enemy);
    return lamp->id();
}

// Detección del enemigo dentro del cono y sin obstáculos.
bool flashlightHits(GameObject& enemy, GameObject::ID player, GameObject::ID lamp) {
    auto& scene = enemy.scene();
    auto* source = scene.find(lamp);
    if (!source || !source->isActiveInHierarchy())
        return false;
    const auto* light = source->getComponent<SpotLight>();
    if (!light || !light->isEnabled())
        return false;
    const auto* collider = enemy.getComponent<Collider>();
    const auto target = collider ? center(collider->worldVolume())
                                 : enemy.transform().worldPosition() + glm::vec3(0, Height, 0);
    const auto origin = light->position();
    const auto delta = target - origin;
    const float distance = glm::length(delta);
    if (distance < 1e-5f || distance > light->range)
        return false;
    if (glm::dot(delta / distance, light->direction()) < std::cos(glm::radians(light->outerAngle)))
        return false;
    return unobstructed(scene, origin, target, player, enemy.id());
}
