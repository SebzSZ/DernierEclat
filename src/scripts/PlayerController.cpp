#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <utility>
#include <iostream>
#include "game/LabyrinthConfig.h"
#include "game/GameHud.h"
#include "scene/Scene.h"

#include "collision/CollisionMovement.h"
#include "collision/CollisionSystem.h"
#include "collision/CollisionTypes.h"
#include "components/Animator.h"
#include "core/Input.h"
#include "scene/GameObject.h"

namespace {
    class PlayerController final : public Component {
    public:
        PlayerController(Input& input, GameHud& hud, Animator* animator, float walkSpeed, float runSpeed,
                         std::size_t idleClip, std::size_t moveClip, GameObject::ID camera)
            : input_(input), hud_(hud), animator_(animator), walkSpeed_(walkSpeed), runSpeed_(runSpeed),
              idleClip_(idleClip), moveClip_(moveClip), camera_(camera) {}

    private:

        // Inicialización de los clips de animación.
        void onStart() override {
            if (!animator_)
                return;
            if (idleClip_ >= animator_->clips().size() || moveClip_ >= animator_->clips().size()) {
                animator_ = nullptr;
                return;
            }
            for (std::size_t i = 0; i < animator_->clips().size(); ++i)
                std::cout << "[Player] Clip " << i << ": " << animator_->clips()[i].name << '\n';
            runClip_ = LabyrinthConfig::PlayerRun;
            if (runClip_ >= animator_->clips().size()) {
                std::cerr << "[Player] Indice de carrera invalido; se usara caminar.\n";
                runClip_ = moveClip_;
            }
            animator_->play(idleClip_);
        }

        // Retroceso de emergencia: salir de una penetración inicial.
        void stepBack() {
            auto& player = object();
            auto& pose = player.transform();
            const auto world = pose.worldMatrix();
            glm::vec2 back(world[2].x, world[2].z);
            if (glm::dot(back, back) <= 1e-8f)
                return;
            back = glm::normalize(back);
            const float distance = 0.4f * LabyrinthConfig::WorldScale;

            const auto result = CollisionMovement::moveXZ(player, back * distance, pose.rotation());
            if (!result.initialPenetration)
                return;

            // Evaluación de posiciones alternativas sin agravar las colisiones.
            auto& system = player.scene().collisions();
            const auto view = system.snapshot();
            const auto* source = view.find(player.id());
            if (!source || source->isTrigger)
                return;

            const auto parent =
                player.parent() ? player.parent()->transform().worldMatrix() : glm::mat4(1.0f);
            const auto inverseParent = glm::inverse(parent);
            const auto penetrations = [&](const WorldVolume& volume) {
                auto hits = system.contacts(view, player.id(), volume, CollisionFilter::Solids);
                hits.erase(std::remove_if(hits.begin(), hits.end(),
                                          [](const auto& hit) {
                                              return hit.contact.state != ContactState::Penetrating;
                                          }),
                           hits.end());
                return hits;
            };

            auto previous = penetrations(source->world);
            glm::mat4 accepted = world;
            bool found = false;
            const int steps = std::max(16, static_cast<int>(std::ceil(distance / 0.05f)));
            for (int i = 1; i <= steps; ++i) {
                auto candidate = world;
                const float offset = distance * static_cast<float>(i) / steps;
                candidate[3] += glm::vec4(back.x * offset, 0, back.y * offset, 0);
                auto hits = penetrations(Collision::transformVolume(source->local, source->type, candidate));
                bool safe = true;
                for (const auto& hit : hits) {
                    const auto old = std::find_if(previous.begin(), previous.end(), [&](const auto& entry) {
                        return entry.other == hit.other;
                    });
                    if (old == previous.end() ||
                        hit.contact.depth > old->contact.depth + Collision::LinearTolerance) {
                        safe = false;
                        break;
                    }
                }
                if (!safe)
                    break;
                if (hits.empty()) {
                    accepted = candidate;
                    found = true;
                }
                previous = std::move(hits);
            }

            // Aplicación de la última posición aceptada.
            if (found) {
                pose.setLocalMatrix(inverseParent * accepted);
                system.recordAcceptedPose(view, player.id());
            }
        }

        // Actualización del jugador por fotograma.
        void onUpdate(float dt) override {
            if (hud_.health() <= 0)
                return;
            namespace Config = LabyrinthConfig;
            if (input_.isFocused() &&
                (input_.isKeyPressed(GLFW_KEY_GRAVE_ACCENT) || input_.isKeyPressed(GLFW_KEY_F8))) {
                stepBack();
                if (animator_)
                    animator_->play(idleClip_, PlaybackMode::Loop);
                return;
            }

            // Entrada de movimiento.
            glm::vec2 direction(0.0f);
            if (input_.isFocused()) {
                if (input_.isKeyDown(GLFW_KEY_W) || input_.isKeyDown(GLFW_KEY_UP))
                    direction.y -= 1;
                if (input_.isKeyDown(GLFW_KEY_S) || input_.isKeyDown(GLFW_KEY_DOWN))
                    direction.y += 1;
                if (input_.isKeyDown(GLFW_KEY_A) || input_.isKeyDown(GLFW_KEY_LEFT))
                    direction.x -= 1;
                if (input_.isKeyDown(GLFW_KEY_D) || input_.isKeyDown(GLFW_KEY_RIGHT))
                    direction.x += 1;
                const auto stick = input_.leftStick();
                direction.x += stick.x;
                direction.y += stick.y;
            }

            // Desplazamiento relativo a la cámara y resolución de colisiones.
            bool moving = false;
            const bool sprintRequested = input_.isFocused() && (input_.isKeyDown(GLFW_KEY_LEFT_SHIFT) ||
                                                                input_.isKeyDown(GLFW_KEY_RIGHT_SHIFT) ||
                                                                input_.isGamepadButtonDown(GLFW_GAMEPAD_BUTTON_B));
            const bool running = sprintRequested && !exhausted_ && stamina_ > 0.0f;
            if (glm::dot(direction, direction) > 0.0f) {
                direction = glm::normalize(direction);
                if (const auto* camera = object().scene().find(camera_)) {
                    const auto forward3 = camera->transform().rotation() * glm::vec3(0, 0, -1);
                    glm::vec2 forward(forward3.x, forward3.z);
                    if (glm::dot(forward, forward) > 1e-6f) {
                        forward = glm::normalize(forward);
                        const glm::vec2 right(-forward.y, forward.x);
                        direction = right * direction.x - forward * direction.y;
                    }
                }
                const float speed = running ? runSpeed_ : walkSpeed_;
                const float yaw = std::atan2(-direction.x, -direction.y);
                const auto rotation = glm::angleAxis(yaw, glm::vec3(0, 1, 0));
                const auto result = CollisionMovement::moveXZ(object(), direction * speed * dt, rotation);
                const glm::vec2 displacement(result.displacement.x, result.displacement.z);
                moving = glm::dot(displacement, displacement) >
                         Collision::LinearTolerance * Collision::LinearTolerance;
            }

            // Consumo y recuperación de stamina según el desplazamiento real.
            if (moving && running) {
                stamina_ = std::max(0.0f, stamina_ - Config::StaminaDrain * dt);
                recoveryWalkTime_ = 0.0f;
                if (stamina_ <= 0.0f)
                    exhausted_ = true;
            } else if (moving) {
                const float previous = recoveryWalkTime_;
                recoveryWalkTime_ += dt;
                const float recoveryTime = std::max(0.0f, recoveryWalkTime_ - Config::StaminaRecoveryDelay) -
                                           std::max(0.0f, previous - Config::StaminaRecoveryDelay);
                stamina_ = std::min(static_cast<float>(Config::MaxStamina),
                                    stamina_ + Config::StaminaRecovery * recoveryTime);
                if (exhausted_ && stamina_ >= Config::StaminaResume)
                    exhausted_ = false;
            }

            // Actualización del HUD y selección de la animación.
            hud_.setStamina(static_cast<int>(std::ceil(stamina_)));

            if (animator_)
                animator_->play(moving ? (running ? runClip_ : moveClip_) : idleClip_, PlaybackMode::Loop);
        }

        // Referencias y estado del jugador.
        Input& input_;
        GameHud& hud_;
        float stamina_ = static_cast<float>(LabyrinthConfig::MaxStamina);
        float recoveryWalkTime_ = 0.0f;
        bool exhausted_ = false;
        Animator* animator_;
        float walkSpeed_, runSpeed_;
        std::size_t idleClip_, moveClip_, runClip_ = 0;
        GameObject::ID camera_;
    };
}

void attachPlayerController(GameObject& player, Input& input, GameHud& hud, Animator* animator,
                            float walkSpeed, float runSpeed, std::size_t idleClip, std::size_t moveClip,
                            GameObject::ID camera) {
    player.addComponent(std::make_unique<PlayerController>(input, hud, animator, walkSpeed, runSpeed,
                                                           idleClip, moveClip, camera));
}
