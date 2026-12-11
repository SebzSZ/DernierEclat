#include <array>
#include <cstddef>
#include <limits>
#include <memory>
#include "core/Application.h"
#include "components/AudioSource.h"
#include "game/GameHud.h"
#include "game/LabyrinthNavigation.h"

namespace {
    using ID = GameObject::ID;
    constexpr std::array<const char*, GameAssets::MaxObjects> CollectibleMessages = {
        u8"Ellos dijeron que era seguro... Primer objeto obtenido.",
        u8"Están por todos lados, no hay fin... Segundo objeto obtenido.",
        u8"Cada vez hay más, cada... Tercer objeto obtenido.",
        u8"Todos somos uno... ¡La salida se ha abierto! ¡Corre!"};

    class GameProgress final : public Component {
    public:
        GameProgress(Application& app, GameHud& hud, ID player, std::array<ID, 4> objects,
                     std::array<ID, 4> fakes, ID entrance, ID exit)
            : app_(app), hud_(hud), player_(player), objects_(objects), fakes_(fakes), entrance_(entrance),
              exit_(exit) {}

    private:
        void onStart() override {
            hud_.showNotice(u8"Encuentra los cuatro objetos y ve a la entrada.", 5);
        }
        void onUpdate(float) override {
            if (hud_.health() <= 0)
                return;
            auto& scene = object().scene();
            auto* player = scene.find(player_);
            if (!player)
                return;
            const auto pos = player->transform().worldPosition();

            // Búsqueda del objeto interactivo más cercano y visible.
            const auto view = scene.collisions().snapshot();
            GameObject* nearest = nullptr;
            bool real = false;
            float best = std::numeric_limits<float>::infinity();
            const auto inspect = [&](ID id, bool collectible) {
                auto* candidate = scene.find(id);
                if (!candidate || !scene.collisions().intersects(view, player_, id))
                    return;
                const auto target = candidate->transform().worldPosition();
                if (!LabyrinthNavigation::clear(LabyrinthNavigation::xz(pos),
                                                LabyrinthNavigation::xz(target)))
                    return;
                const auto d = glm::length(target - pos);
                if (d < best) {
                    best = d;
                    nearest = candidate;
                    real = collectible;
                }
            };
            for (auto id : objects_)
                inspect(id, true);
            for (auto id : fakes_)
                inspect(id, false);

            // Indicador de interacción.
            hud_.showInteraction(nearest != nullptr);
            if (nearest)
                hud_.setInteractionText(real ? "E para abrir cofre" : "E para examinar");

            // Recolección, apertura de la salida o penalización por señuelo.
            if (nearest && (app_.input().isKeyPressed(GLFW_KEY_E) ||
                            app_.input().isGamepadButtonPressed(GLFW_GAMEPAD_BUTTON_A))) {
                scene.destroyObject(nearest);
                hud_.showInteraction(false);
                if (real) {
                    if (auto* audio = object().getComponent<AudioSource>())
                        audio->play();
                    hud_.setCollected(hud_.collected() + 1);
                    const int collected = hud_.collected();
                    if (collected == GameAssets::MaxObjects) {
                        if (auto* gate = scene.find(entrance_))
                            scene.destroyObject(gate);
                    }
                    hud_.showNotice(CollectibleMessages[static_cast<std::size_t>(collected - 1)],
                                    collected == GameAssets::MaxObjects ? 6.0f : 2.0f);
                } else {
                    hud_.setHealth(hud_.health() - 1);
                    if (auto* hitSound = player->getComponent<AudioSource>())
                        hitSound->play();
                    if (hud_.health() == 0) {
                        app_.changeScene("DefeatScene");
                        return;
                    }
                    hud_.showNotice(u8"¡Era una trampa!", 2);
                }
            }

            // Comprobación de la condición de victoria.
            if (hud_.collected() == GameAssets::MaxObjects &&
                scene.collisions().intersects(view, player_, exit_))
                app_.changeScene("VictoryScene");
        }

        // Referencias a los elementos de la partida.
        Application& app_;
        GameHud& hud_;
        ID player_;
        std::array<ID, 4> objects_;
        std::array<ID, 4> fakes_;
        ID entrance_, exit_;
    };
}
void attachGameProgress(GameObject& manager, Application& app, GameHud& hud, GameObject::ID player,
                        std::array<GameObject::ID, 4> objects, std::array<GameObject::ID, 4> fakes,
                        GameObject::ID entrance, GameObject::ID exit) {
    manager.addComponent(std::make_unique<GameProgress>(app, hud, player, objects, fakes, entrance, exit));
}
