#include <algorithm>
#include <cmath>
#include <memory>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#include "components/Collider.h"
#include "core/Input.h"
#include "game/LabyrinthConfig.h"
#include "game/LabyrinthData.h"
#include "scene/Scene.h"

namespace {
    namespace Config = LabyrinthConfig;

    // Intersección del trayecto de cámara con una caja expandida.
    float firstHit(glm::vec3 start, glm::vec3 delta, glm::vec3 lo, glm::vec3 hi) {
        const glm::vec3 margin(Config::CameraCollisionRadius);
        lo -= margin;
        hi += margin;
        float enter = 0.0f, exit = 1.0f;
        for (int i = 0; i < 3; ++i) {
            if (std::abs(delta[i]) < 1e-6f) {
                if (start[i] < lo[i] || start[i] > hi[i])
                    return 1.0f;
                continue;
            }
            float a = (lo[i] - start[i]) / delta[i];
            float b = (hi[i] - start[i]) / delta[i];
            if (a > b)
                std::swap(a, b);
            enter = std::max(enter, a);
            exit = std::min(exit, b);
            if (enter > exit)
                return 1.0f;
        }
        return enter;
    }

    class FollowCamera final : public Component {
    public:
        FollowCamera(Input& input, GameObject::ID target, GameObject::ID gate)
            : input_(input), target_(target), gate_(gate) {}

    private:
        void onUpdate(float dt) override {
            auto& scene = object().scene();
            const auto* target = scene.find(target_);
            if (!target)
                return;

            // Órbita controlada por el ratón.
            if (input_.isFocused()) {
                input_.requestCursorCapture();
                const auto delta = input_.mouseDelta();
                yaw_ = std::remainder(yaw_ - delta.x * Config::CameraMouseSensitivity, glm::radians(360.0f));
                pitch_ = std::clamp(pitch_ + delta.y * Config::CameraMouseSensitivity, glm::radians(-10.0f),
                                    glm::radians(35.0f));
                const auto stick = input_.rightStick();
                yaw_ = std::remainder(yaw_ - stick.x * Config::CameraGamepadSensitivity * dt,
                                      glm::radians(360.0f));
                pitch_ = std::clamp(pitch_ + stick.y * Config::CameraGamepadSensitivity * dt,
                                    glm::radians(-10.0f), glm::radians(35.0f));
            }

            // Posición deseada y comprobación de obstáculos.
            const auto center =
                target->transform().worldPosition() + glm::vec3(0, Config::CameraTargetHeight, 0);
            const glm::vec3 backward(std::sin(yaw_) * std::cos(pitch_), std::sin(pitch_),
                                     std::cos(yaw_) * std::cos(pitch_));
            const glm::vec3 delta = backward * Config::CameraDistance;
            float fraction = 1.0f;
            for (const auto& wall : LabyrinthData::Walls)
                fraction = std::min(fraction, firstHit(center, delta, wall.min * Config::WorldScale,
                                                       wall.max * Config::WorldScale));
            if (auto* gate = scene.find(gate_)) {
                if (auto* collider = gate->getComponent<Collider>(); collider && collider->isEnabled() &&
                                                                     gate->isActiveInHierarchy() &&
                                                                     !collider->isTrigger()) {
                    const auto volume = collider->worldVolume();
                    if (const auto* box = std::get_if<AABB>(&volume))
                        fraction = std::min(fraction, firstHit(center, delta, box->min, box->max));
                }
            }
            const float safeDistance = std::max(0.04f * Config::WorldScale,
                                                Config::CameraDistance * fraction -
                                                    (fraction < 1.0f ? 0.03f * Config::WorldScale : 0.0f));
            // Acortar inmediatamente; recuperar distancia gradualmente al despejarse el camino.
            distance_ = std::min(safeDistance, distance_ + std::max(0.0f, dt) * 8.0f * Config::WorldScale);

            // Aplicación de la posición y orientación de cámara.
            const auto eye = center + backward * distance_;
            transform().setPosition(eye);
            transform().setRotation(
                glm::quat_cast(glm::mat3(glm::inverse(glm::lookAt(eye, center, glm::vec3(0, 1, 0))))));
        }

        // Estado de la cámara.
        Input& input_;
        GameObject::ID target_, gate_;
        float yaw_ = 0.0f;
        float pitch_ = glm::radians(Config::CameraPitch);
        float distance_ = Config::CameraDistance;
    };
}

void attachFollowCamera(GameObject& camera, Input& input, GameObject::ID target, GameObject::ID gate) {
    camera.addComponent(std::make_unique<FollowCamera>(input, target, gate));
}
