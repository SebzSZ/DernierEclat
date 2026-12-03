#include <cmath>
#include <glm/gtc/constants.hpp>
#include <memory>

#include "scene/BehaviorRegistry.h"
#include "scene/Transform.h"

namespace {
    class OrbitController final : public Component {
    public:
        explicit OrbitController(float angularSpeed)
            : angularSpeed_(angularSpeed) {}

    protected:
        void onStart() override {
            // La esfera es hija del cubo; su posición local define la órbita.
            const glm::vec3 offset = transform().position();
            radius_ = glm::length(glm::vec2(offset.x, offset.z));
            height_ = offset.y;
            angle_ = std::atan2(offset.z, offset.x);
        }

        void onUpdate(float deltaTime) override {
            angle_ = std::remainder(
                angle_ + angularSpeed_ * deltaTime,
                glm::two_pi<float>());

            transform().setPosition({
                radius_ * std::cos(angle_),
                height_,
                radius_ * std::sin(angle_)
            });
        }

    private:
        float angularSpeed_;
        float radius_ = 0.0f;
        float height_ = 0.0f;
        float angle_ = 0.0f;
    };

    std::unique_ptr<Component> createOrbitController(
        BehaviorContext&,
        const BehaviorParameters& parameters) {

        parameters.allowOnly({"speed"});
        const float speed = parameters.get("speed", 1.0f);

        return std::make_unique<OrbitController>(speed);
    }

    const BehaviorRegistration registration(
        "OrbitController",
        createOrbitController);
}