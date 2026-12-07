#include <algorithm>
#include <cmath>

#include "core/Input.h"
#include "core/Console.h"
#include "scene/BehaviorRegistry.h"
#include "scene/Transform.h"

namespace {
    class FreeCameraController final : public Component {
    public:
        FreeCameraController(Input& input, float speed, float sensitivity, float boost, bool referenceViews)
            : input_(input), speed_(speed), sensitivity_(sensitivity), boost_(boost), referenceViews_(referenceViews) {}

    protected:
        // Recupera yaw y pitch de la orientación existente para evitar un salto al tomar el control.
        void onStart() override {
            const glm::vec3 forward = transform().rotation() * glm::vec3(0, 0, -1);
            yaw_ = glm::degrees(std::atan2(-forward.x, -forward.z));
            pitch_ = glm::degrees(std::asin(std::clamp(forward.y, -1.0f, 1.0f)));
            // Evita alcanzar los polos, donde la orientación horizontal deja de ser única.
            pitch_ = std::clamp(pitch_, -89.0f, 89.0f);
            if (referenceViews_)
                Console::field("F7 / F8", "Cámara de referencia general / cercana (ModelLightScene)");
        }

        void onUpdate(float deltaTime) override {
            if (!input_.isFocused()) return;
            if (referenceViews_) {
                if (input_.isKeyPressed(GLFW_KEY_F7)) {
                    transform().setPosition({7.0f, 5.0f, 11.0f});
                    yaw_ = 32.0f; pitch_ = -20.0f;
                    transform().setRotation(glm::vec3(pitch_, yaw_, 0));
                }
                if (input_.isKeyPressed(GLFW_KEY_F8)) {
                    transform().setPosition({1.8f, 4.2f, 2.9f});
                    yaw_ = 32.0f; pitch_ = -10.0f;
                    transform().setRotation(glm::vec3(pitch_, yaw_, 0));
                }
            }
            if (input_.isMouseButtonDown(GLFW_MOUSE_BUTTON_RIGHT)) {
                input_.requestCursorCapture();
                const auto delta = input_.mouseDelta();
                // El delta del ratón ya es desplazamiento; no se multiplica por tiempo.
                yaw_ = std::remainder(yaw_ - delta.x * sensitivity_, 360.0f);
                pitch_ = std::clamp(pitch_ - delta.y * sensitivity_, -89.0f, 89.0f);
                const auto yaw = glm::angleAxis(glm::radians(yaw_), glm::vec3(0, 1, 0));
                const auto pitch = glm::angleAxis(glm::radians(pitch_), glm::vec3(1, 0, 0));
                transform().setRotation(yaw * pitch);
            }

            glm::vec3 direction(0.0f);
            if (input_.isKeyDown(GLFW_KEY_W)) direction.z -= 1;
            if (input_.isKeyDown(GLFW_KEY_S)) direction.z += 1;
            if (input_.isKeyDown(GLFW_KEY_A)) direction.x -= 1;
            if (input_.isKeyDown(GLFW_KEY_D)) direction.x += 1;
            if (glm::dot(direction, direction) > 0) {
                const bool fast = input_.isKeyDown(GLFW_KEY_LEFT_SHIFT) || input_.isKeyDown(GLFW_KEY_RIGHT_SHIFT);
                const float distance = speed_ * (fast ? boost_ : 1.0f) * deltaTime;
                // Convierte dirección local a coordenadas del padre antes de trasladar.
                // Normaliza para no aumentar la velocidad al combinar direcciones.
                const glm::vec3 movement = transform().rotation() * glm::normalize(direction);
                transform().translate(movement * distance);
            }
        }

    private:
        Input& input_;
        float speed_;
        float sensitivity_;
        float boost_;
        float yaw_ = 0;
        float pitch_ = 0;
        bool referenceViews_;
    };

    // ==============================
    // Fábrica y registro del comportamiento
    // ==============================
    std::unique_ptr<Component> create(BehaviorContext& context, const BehaviorParameters& parameters) {
        return std::make_unique<FreeCameraController>(context.input, parameters.get("speed", 5.0f), parameters.get("sensitivity", 0.12f), parameters.get("boost", 3.0f), parameters.get("referenceViews", 0) != 0);
    }

    const BehaviorRegistration registration("FreeCameraController", create);
}
