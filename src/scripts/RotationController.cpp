#include "core/Input.h"
#include "scene/BehaviorRegistry.h"
#include "scene/Transform.h"

namespace {
    class RotationController final : public Component {
    public:
        // ==============================
        // Constructor
        // ==============================
        RotationController(Input& input, float speed) : input_(input), speed_(speed) {}

    protected:
        // ==============================
        // Rotaciones sobre los ejes locales
        // ==============================
        void onUpdate(float deltaTime) override {
            const float step = speed_ * deltaTime;
            const float x = (input_.isKeyDown(GLFW_KEY_I) ? 1.0f : 0.0f) - (input_.isKeyDown(GLFW_KEY_K) ? 1.0f : 0.0f);
            const float y = (input_.isKeyDown(GLFW_KEY_J) ? 1.0f : 0.0f) - (input_.isKeyDown(GLFW_KEY_L) ? 1.0f : 0.0f);
            const float z = (input_.isKeyDown(GLFW_KEY_U) ? 1.0f : 0.0f) - (input_.isKeyDown(GLFW_KEY_O) ? 1.0f : 0.0f);
            if (x != 0) transform().rotate(x * step, {1, 0, 0});
            if (y != 0) transform().rotate(y * step, {0, 1, 0});
            if (z != 0) transform().rotate(z * step, {0, 0, 1});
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
        parameters.allowOnly({"degreesPerSecond"});
        return std::make_unique<RotationController>(context.input, parameters.get("degreesPerSecond", 90.0f));
    }

    const BehaviorRegistration registration("Rotation", create);
}
