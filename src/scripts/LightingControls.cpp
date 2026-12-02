#include <cmath>
#include <stdexcept>

#include "core/Console.h"
#include "core/Input.h"
#include "components/DirectionalLight.h"
#include "scene/BehaviorRegistry.h"
#include "scene/GameObject.h"

namespace {
    class LightingControls final : public Component {
    public:
        // ==============================
        // Entrada del control de comprobación
        // ==============================
        explicit LightingControls(Input& input) : input_(input) {}
    protected:
        // ==============================
        // Estado inicial y diagnóstico
        // ==============================
        void onStart() override {
            if (object().parent())
                throw std::logic_error("[LightingControls] La luz de comprobacion debe ser raiz.");
            light_ = object().getComponent<DirectionalLight>();
            if (!light_) throw std::logic_error("[LightingControls] Falta DirectionalLight.");
            const auto rays = light_->direction();
            pitch_ = glm::degrees(std::asin(glm::clamp(rays.y, -1.0f, 1.0f)));
            yaw_ = glm::degrees(std::atan2(-rays.x, -rays.z));
            report();
        }
        // ==============================
        // Luz dinámica y calidad de sombras
        // ==============================
        void onUpdate(float dt) override {
            const float yawAxis = static_cast<float>(input_.isKeyDown(GLFW_KEY_X)) - input_.isKeyDown(GLFW_KEY_Z);
            const float pitchAxis = static_cast<float>(input_.isKeyDown(GLFW_KEY_V)) - input_.isKeyDown(GLFW_KEY_C);
            const bool rotating = yawAxis != 0 || pitchAxis != 0;
            if (rotating) {
                yaw_ += yawAxis * 45.0f * dt;
                pitch_ = glm::clamp(pitch_ + pitchAxis * 45.0f * dt, -85.0f, -10.0f);
                transform().setRotation(glm::vec3(pitch_, yaw_, 0.0f));
            }
            bool changed = wasRotating_ && !rotating;
            wasRotating_ = rotating;
            const int sizes[] = {256, 512, 1024, 2048};
            for (int i = 0; i < 4; ++i) {
                if (input_.isKeyPressed(GLFW_KEY_1 + i)) {
                    light_->shadows.resolution = sizes[i];
                    changed = true;
                }
            }
            if (input_.isKeyPressed(GLFW_KEY_B)) {
                light_->shadows.filtered = !light_->shadows.filtered;
                changed = true;
            }
            if (changed || input_.isKeyPressed(GLFW_KEY_H)) report();
        }
    private:
        // ==============================
        // Información para la revisión manual
        // ==============================
        void report() const {
            const auto rays = light_->direction();
            Console::event("Luz direccional", "Estado actual");
            Console::field("Dirección de rayos", "Vector unitario en los ejes globales");
            Console::field("Componentes X / Y / Z", Console::number(rays.x) + " / " +
                           Console::number(rays.y) + " / " + Console::number(rays.z));
            Console::field("Resolución", std::to_string(light_->shadows.resolution) + " x " +
                           std::to_string(light_->shadows.resolution) + " px");
            Console::field("Filtro de sombras", light_->shadows.filtered ? "PCF 3x3 (suavizado)" : "Sin filtro (bordes definidos)");
        }
        Input& input_;
        DirectionalLight* light_ = nullptr;
        float yaw_ = 0.0f;
        float pitch_ = -55.0f;
        bool wasRotating_ = false;
    };

    // ==============================
    // Registro automático del componente
    // ==============================
    std::unique_ptr<Component> create(BehaviorContext& context, const BehaviorParameters& parameters) {
        parameters.allowOnly({});
        return std::make_unique<LightingControls>(context.input);
    }
    const BehaviorRegistration registration("LightingControls", create);
}
