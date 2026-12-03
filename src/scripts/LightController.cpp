#include <cmath>

#include "core/Console.h"
#include "core/Input.h"
#include "components/DirectionalLight.h"
#include "components/PointLight.h"
#include "components/SpotLight.h"
#include "graphics/LightingSettings.h"
#include "scene/BehaviorRegistry.h"
#include "scene/GameObject.h"
#include "scene/Scene.h"

namespace {
    class LightController final : public Component {
    public:
        LightController(Input& input, LightingSettings& lighting) : input_(input), lighting_(lighting) {}
    
    protected:
        void onStart() override {
            // Luz direccional
            light_ = object().getComponent<DirectionalLight>();
            const auto rays = light_->direction();
            pitch_ = glm::degrees(std::asin(glm::clamp(rays.y, -1.0f, 1.0f)));
            yaw_ = glm::degrees(std::atan2(-rays.x, -rays.z));

            // Luces puntuales y spot
            for (const auto& entry : object().scene().objects()) {
                if (!entry->isActiveInHierarchy())
                    continue;
                
                if (auto* point = entry->getComponent<PointLight>())
                    points_.push_back(point);

                if (auto* spot = entry->getComponent<SpotLight>())
                    spots_.push_back(spot);
            }

            // Imprimit controles
            showControls();
        }

        void onUpdate(float dt) override {
            // Cambiar la rotación de la luz direccional
            const float yawAxis = static_cast<float>(input_.isKeyDown(GLFW_KEY_X)) - input_.isKeyDown(GLFW_KEY_Z);
            const float pitchAxis = static_cast<float>(input_.isKeyDown(GLFW_KEY_V)) - input_.isKeyDown(GLFW_KEY_C);
            const bool rotating = yawAxis != 0 || pitchAxis != 0;
            if (rotating) {
                yaw_ = std::remainder(yaw_ + yawAxis * 45.0f * dt, 360.0f);
                pitch_ = std::remainder(pitch_ + pitchAxis * 45.0f * dt, 360.0f);
                transform().setRotation(glm::vec3(pitch_, yaw_, 0.0f));
            }

            // Cambiar el tamaño del shadow map
            const int sizes[] = {256, 512, 1024, 2048};
            for (int i = 0; i < 4; ++i) {
                if (input_.isKeyPressed(GLFW_KEY_1 + i)) {
                    lighting_.resolution = sizes[i];
                }
            }

            // Alternar el filtrado
            if (input_.isKeyPressed(GLFW_KEY_B)) {
                lighting_.filtered = !lighting_.filtered;
            }

            // Alternar luz direccional
            if (input_.isKeyPressed(GLFW_KEY_F1))
                light_->setEnabled(!light_->isEnabled());

            // Alternar luces puntuales
            if (input_.isKeyPressed(GLFW_KEY_F2)) {
                for (PointLight* point : points_)
                    point->setEnabled(!point->isEnabled());
            }

            // Alternar luces puntuales
            if (input_.isKeyPressed(GLFW_KEY_F3)) {
                for (SpotLight* spot : spots_)
                    spot->setEnabled(!spot->isEnabled());
            }
        }
    
    private:
        Input& input_;
        LightingSettings& lighting_;
        DirectionalLight* light_;
        std::vector<PointLight*> points_;
        std::vector<SpotLight*> spots_;
        float yaw_ = 0;
        float pitch_ = -55;
        bool wasRotating_ = false;

        void showControls() {
            Console::begin("CONTROLES DE ILUMINACIÓN", "S");

            Console::group("Luz direccional");
            Console::field("Z / X", "Disminuir / aumentar el giro horizontal");
            Console::field("C / V", "Inclinar los rayos hacia abajo / horizonte");
            Console::field("F1", "Encender o apagar la luz direccional");

            Console::group("Luces puntuales y spotlight");
            Console::field("F2", "Alternar todas las luces puntuales");
            Console::field("F3", "Alternar todos los spotlights");

            Console::group("Sombras");
            Console::field("1 / 2 / 3 / 4", "Resolución: 256 / 512 / 1024 / 2048 px");
            Console::field("B", "Alternar filtrado PCF");

            Console::end();
        }
    };

    // ==============================
    // Fábrica y registro del comportamiento
    // ==============================
    std::unique_ptr<Component> create(BehaviorContext& context, const BehaviorParameters& parameters) {
        parameters.allowOnly({});
        return std::make_unique<LightController>(context.input, context.lighting);
    }
    const BehaviorRegistration registration("LightController", create);
}