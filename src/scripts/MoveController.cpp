#include "core/Input.h"
#include "scene/BehaviorRegistry.h"
#include "scene/Transform.h"

namespace {
    class MoveController final : public Component {
    public:
        // ==============================
        // Constructor
        // ==============================
        MoveController(Input& input, float speed) : input_(input), speed_(speed) {}

    protected:
        // ==============================
        // Movimiento sobre los ejes del padre
        // ==============================
        void onUpdate(float deltaTime) override {
            glm::vec3 direction(0.0f);
            if (input_.isKeyDown(GLFW_KEY_UP)) direction.z -= 1;
            if (input_.isKeyDown(GLFW_KEY_DOWN)) direction.z += 1;
            if (input_.isKeyDown(GLFW_KEY_LEFT)) direction.x -= 1;
            if (input_.isKeyDown(GLFW_KEY_RIGHT)) direction.x += 1;
            if (input_.isKeyDown(GLFW_KEY_Q)) direction.y += 1;
            if (input_.isKeyDown(GLFW_KEY_E)) direction.y -= 1;
            if (glm::dot(direction, direction) > 0)
                transform().translate(glm::normalize(direction) * speed_ * deltaTime);
        }

    private:
        // ==============================
        // Estado interno
        // ==============================
        Input& input_;
        float speed_;
    };
}

namespace {
    // ==============================
    // Fábrica y registro del comportamiento
    // ==============================
    std::unique_ptr<Component> create(BehaviorContext& context, const BehaviorParameters& parameters) {
        parameters.allowOnly({"speed"});
        return std::make_unique<MoveController>(context.input, parameters.get("speed", 5.0f));
    }

    const BehaviorRegistration registration("Move", create);
}
