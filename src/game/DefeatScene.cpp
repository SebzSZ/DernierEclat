#include "game/ScreenUI.h"
#include "scene/SceneRegistry.h"

namespace {
    void build(Application& app, const std::filesystem::path& assets) {

        // Fondo y mensajes de resultado.
        ScreenUI::background(app, assets,
                             std::filesystem::exists(assets / GameAssets::Defeat) ? GameAssets::Defeat
                                                                                  : GameAssets::Menu,
                             {0.25f, 0.08f, 0.10f, 1});
        ScreenUI::text(app, assets, "Derrota", {220, 300}, 110);
        ScreenUI::text(app, assets, u8"R para comenzar una nueva partida", {230, 650}, 42);
        ScreenUI::text(app, assets, "ESC para salir", {230, 740}, 32);

        // Control de reinicio de partida.
        app.scene().createObject("Controles de resultado")->addComponent<ScreenUI::ResultControls>(app);
    }
    const SceneRegistration registration("DefeatScene", build);
}
