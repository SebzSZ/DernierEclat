#include <cmath>
#include <limits>

#include "core/Input.h"
#include "collision/CollisionMovement.h"
#include "components/Collider.h"
#include "components/Animator.h"
#include "scene/BehaviorRegistry.h"

namespace {
    class AnimatedCharacterController final : public Component {
    public:
        AnimatedCharacterController(Input& input,float speed,std::size_t idle,std::size_t moving,float yaw)
            : input_(input),speed_(speed),idle_(idle),moving_(moving),yawOffset_(yaw) {}
    private:
        void onStart() override {
            animator_=object().getComponent<Animator>();
            if (!animator_ || idle_>=animator_->clips().size() || moving_>=animator_->clips().size())
                throw std::runtime_error("[Character] Se requieren Animator y dos indices de clips validos.");
            animator_->play(idle_);
        }
                void onUpdate(float dt) override {
            glm::vec3 direction(0);
            if (input_.isFocused()) {
                if (input_.isKeyDown(GLFW_KEY_UP)) direction.z -= 1;
                if (input_.isKeyDown(GLFW_KEY_DOWN)) direction.z += 1;
                if (input_.isKeyDown(GLFW_KEY_LEFT)) direction.x -= 1;
                if (input_.isKeyDown(GLFW_KEY_RIGHT)) direction.x += 1;
            }
            const bool requested = glm::dot(direction, direction) > 0 && speed_ > 0;
            bool moving = false;
            if (requested) {
                direction = glm::normalize(direction);
                const float yaw = glm::degrees(std::atan2(-direction.x, -direction.z)) + yawOffset_;
                auto* collider = object().getComponent<Collider>();
                if (collider && collider->isEnabled()) {
                    const auto target = glm::quat(glm::radians(glm::vec3(0, yaw, 0)));
                    const auto result = CollisionMovement::moveXZ(object(),
                        glm::vec2(direction.x, direction.z) * speed_ * dt, target);
                    const glm::vec2 accepted(result.displacement.x, result.displacement.z);
                    moving = glm::dot(accepted, accepted) >
                        Collision::LinearTolerance * Collision::LinearTolerance;
                } else {
                    // Conserva el comportamiento previo cuando no hay collider habilitado.
                    transform().translate(direction * speed_ * dt);
                    transform().setRotation(glm::vec3(0, yaw, 0));
                    moving = true;
                }
            }
            animator_->play(moving ? moving_ : idle_, PlaybackMode::Loop);
        }
        Input& input_;
        float speed_;
        std::size_t idle_,moving_;
        float yawOffset_;
        Animator* animator_=nullptr; // Pertenece al mismo objeto, no se elimina individualmente.
    };
    std::unique_ptr<Component> create(BehaviorContext& context,const BehaviorParameters& p) {
        const auto index = [](float value) {
            if (!std::isfinite(value) || value < 0 ||
                static_cast<long double>(value) >=
                    static_cast<long double>(std::numeric_limits<std::size_t>::max()))
                throw std::invalid_argument("[Character] Indice de clip invalido.");
            return static_cast<std::size_t>(value);
        };
        const float speed=p.get("speed",3), yaw=p.get("yawOffset",0);
        return std::make_unique<AnimatedCharacterController>(
            context.input,speed,index(p.get("idleClip",0)),index(p.get("moveClip",1)),yaw);
    }
    const BehaviorRegistration registration("AnimatedCharacterController",create);
}
