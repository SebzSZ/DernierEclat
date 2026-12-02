#include "core/Console.h"
#include "core/Input.h"
#include "scene/BehaviorRegistry.h"
#include "scene/Transform.h"

namespace {
    class OrbitController final : public Component {
    public:
        // ==============================
        // Constructor
        // ==============================
        OrbitController(Input& input, float speed) : input_(input), speed_(speed) {}

    protected:
        // ==============================
        // Giro del pivote orbital
        // ==============================
        void onUpdate(float deltaTime) override {
            if (input_.isKeyPressed(GLFW_KEY_P)) {
                paused_ = !paused_;
                Console::event("Órbita", paused_ ? "Pausada" : "Reanudada");
            }
            if (!paused_) transform().rotate(speed_ * deltaTime, {0, 1, 0});
        }

    private:
        // ==============================
        // Estado interno
        // ==============================
        Input& input_;
        float speed_;
        bool paused_ = false;
    };
}

namespace {
    // ==============================
    // Fábrica y registro del comportamiento
    // ==============================
    std::unique_ptr<Component> create(BehaviorContext& context, const BehaviorParameters& parameters) {
        parameters.allowOnly({"degreesPerSecond"});
        return std::make_unique<OrbitController>(context.input, parameters.get("degreesPerSecond", 40.0f));
    }

    const BehaviorRegistration registration("Orbit", create);
}
