#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>

#include "components/PointLight.h"
#include "graphics/LightingSettings.h"
#include "scene/Scene.h"

namespace {
    class ChestLights final : public Component {
    public:
        explicit ChestLights(std::array<GameObject::ID, 8> lights) : lights_(lights) {}

    private:
        void onUpdate(float) override {
            auto& scene = object().scene();
            const auto position = transform().worldPosition();

            // Recopilación de luces de cofres y señuelos aún presentes.
            std::array<std::pair<float, PointLight*>, 8> candidates{};
            std::size_t count = 0;
            for (auto id : lights_) {
                auto* entry = scene.find(id);
                if (!entry || !entry->isActiveInHierarchy())
                    continue;
                auto* light = entry->getComponent<PointLight>();
                if (!light)
                    continue;
                const auto delta = light->position() - position;
                candidates[count++] = {glm::dot(delta, delta), light};
                light->setEnabled(false);
            }

            // Presupuesto de luces puntuales del renderer.
            std::size_t available = LightingSettings::MaxPointLights;
            for (const auto& entry : scene.objects()) {
                if (!entry->isActiveInHierarchy())
                    continue;
                if (const auto* light = entry->getComponent<PointLight>(); light && light->isEnabled()) {
                    if (available > 0)
                        --available;
                }
            }

            // Activación de las luces más cercanas al jugador.
            std::sort(candidates.begin(), candidates.begin() + count,
                      [](const auto& a, const auto& b) { return a.first < b.first; });
            for (std::size_t i = 0; i < std::min(count, available); ++i)
                candidates[i].second->setEnabled(true);
        }

        std::array<GameObject::ID, 8> lights_;
    };
}

void attachChestLights(GameObject& player, std::array<GameObject::ID, 8> lights) {
    player.addComponent<ChestLights>(lights);
}
