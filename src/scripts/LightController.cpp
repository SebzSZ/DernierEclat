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
        LightController(Input& input, LightingSettings& lighting, bool constantAmbient, bool compareVolume)
            : input_(input), lighting_(lighting), constantAmbient_(constantAmbient), compareVolume_(compareVolume) {}
    
    protected:
        void onStart() override {
            // Luz direccional
            light_ = object().getComponent<DirectionalLight>();
            referenceIntensity_ = light_->intensity;
            referenceExtent_ = light_->shadows.halfExtent;
            referenceSnap_ = light_->shadows.snapToTexels;
            const auto rays = light_->direction();
            pitch_ = glm::degrees(std::asin(glm::clamp(rays.y, -1.0f, 1.0f)));
            yaw_ = glm::degrees(std::atan2(-rays.x, -rays.z));

            // Imprimir controles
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
            if (input_.isKeyPressed(GLFW_KEY_F1)) {
                // Modo de comparación: conserva el componente y su ambiente.
                if (constantAmbient_) {
                    directEnabled_ = !directEnabled_;
                    light_->intensity = directEnabled_ ? referenceIntensity_ : 0.0f;
                } else {
                    light_->setEnabled(!light_->isEnabled());
                }
            }

            if (input_.isKeyPressed(GLFW_KEY_F4))
                light_->shadows.enabled = !light_->shadows.enabled;
            for (const auto& entry : object().scene().objects()) {
                if (!entry->isActiveInHierarchy()) continue;
                if (input_.isKeyPressed(GLFW_KEY_F5)) {
                    if (auto* point = entry->getComponent<PointLight>())
                        point->shadows.enabled = !point->shadows.enabled;
                }
                if (input_.isKeyPressed(GLFW_KEY_F6)) {
                    if (auto* spot = entry->getComponent<SpotLight>())
                        spot->shadows.enabled = !spot->shadows.enabled;
                }
            }
            if (compareVolume_ && input_.isKeyPressed(GLFW_KEY_F9)) {
                originalVolume_ = !originalVolume_;
                light_->shadows.halfExtent = originalVolume_ ? 15.0f : referenceExtent_;
                light_->shadows.snapToTexels = originalVolume_ ? false : referenceSnap_;
                Console::field("Volumen direccional", originalVolume_ ? "Original: 30 x 30" : "Ajustado a la escena");
            }

            // Alternar luces puntuales
            if (input_.isKeyPressed(GLFW_KEY_F2)) {
                for (const auto& entry : object().scene().objects()) {
                    if (!entry->isActiveInHierarchy()) continue;
                    if (auto* point = entry->getComponent<PointLight>())
                        point->setEnabled(!point->isEnabled());
                }
            }

            // Alternar luces spot
            if (input_.isKeyPressed(GLFW_KEY_F3)) {
                for (const auto& entry : object().scene().objects()) {
                    if (!entry->isActiveInHierarchy()) continue;
                    if (auto* spot = entry->getComponent<SpotLight>())
                        spot->setEnabled(!spot->isEnabled());
                }
            }
        }
    
    private:
        Input& input_;
        LightingSettings& lighting_;
        DirectionalLight* light_;
        float yaw_ = 0;
        float pitch_ = -55;
        bool constantAmbient_;
        bool compareVolume_;
        bool directEnabled_ = true;
        bool originalVolume_ = false;
        bool referenceSnap_ = false;
        float referenceIntensity_ = 0;
        float referenceExtent_ = 15;

        void showControls() {
            Console::begin("CONTROLES DE ILUMINACIÓN", "s");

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
            Console::field("F4 / F5 / F6", "Alternar sombras direccional / puntuales / spot sin apagar luces");
            if (constantAmbient_)
                Console::field("Referencia", "F1 conserva el ambiente; solo alterna intensidad directa");
            if (compareVolume_)
                Console::field("F9", "Comparar volumen ajustado / original (30 x 30, sin alineación)");

            Console::end();
        }
    };

    // ==============================
    // Fábrica y registro del comportamiento
    // ==============================
    std::unique_ptr<Component> create(BehaviorContext& context, const BehaviorParameters& parameters) {
        return std::make_unique<LightController>(context.input, context.lighting,
            parameters.get("constantAmbient", 0) != 0, parameters.get("compareVolume", 0) != 0);
    }
    const BehaviorRegistration registration("LightController", create);
}
