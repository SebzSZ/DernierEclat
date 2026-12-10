#include "game/ScreenUI.h"
#include "scene/SceneRegistry.h"

namespace {
    void build(Application& app, const std::filesystem::path& assets) {
        ScreenUI::background(app, assets, std::filesystem::exists(assets / GameAssets::Victory) ? GameAssets::Victory : GameAssets::Menu, {0.10f, 0.25f, 0.14f, 1});
        ScreenUI::text(app, assets, "Victoria", {220, 300}, 110);
        ScreenUI::text(app, assets, u8"R para comenzar una nueva partida", {230, 650}, 42);
        ScreenUI::text(app, assets, "ESC para salir", {230, 740}, 32);
        app.scene().createObject("Controles de resultado")->addComponent<ScreenUI::ResultControls>(app);
    }
    const SceneRegistration registration("VictoryScene", build);
}
