
#include <filesystem>
#include <memory>
#include <utility>
#include <vector>

#include "components/AudioSource.h"
#include "core/Application.h"
#include "game/GameAssets.h"
#include "game/ScreenUI.h"
#include "scene/SceneRegistry.h"

std::unique_ptr<Component> createMainMenuController(Application& app,
                                                    std::vector<std::vector<UI::Element*>> pages);

namespace {
    void build(Application& app, const std::filesystem::path& assets) {
        auto& scene = app.scene();
        auto& canvas = scene.canvas();

        auto& menuMusic = scene.createObject("Menu Music")->addComponent<AudioSource>();
        menuMusic.clip = app.audio().load(assets / GameAssets::MenuMusic);
        menuMusic.global = true;
        menuMusic.looping = true;
        menuMusic.play();

        auto regularFont = app.fonts().load(assets / GameAssets::Font);
        auto titleFont = app.fonts().load(assets / GameAssets::TitleFont);

        ScreenUI::background(app, assets, {1, 1, 1, 0.75f});

        auto& menuTitle = canvas.createText();
        menuTitle.font = titleFont;
        menuTitle.content = u8"Dernier Éclat";
        menuTitle.position = {500, 180};
        menuTitle.size = 300.0f;
        menuTitle.color = {0.1, 0, 0, 1.00f};
        menuTitle.order = 10;

        auto& menuPlay = canvas.createText();
        menuPlay.font = regularFont;
        menuPlay.content = "Presiona ENTER/A para comenzar";
        menuPlay.position = {190, 660};
        menuPlay.size = 50.0f;
        menuPlay.color = {0.202, 0, 0, 1};
        menuPlay.order = 10;

        auto& menuExit = canvas.createText();
        menuExit.font = regularFont;
        menuExit.content = "ESC/Start para salir";
        menuExit.position = {190, 840};
        menuExit.size = 50.0f;
        menuExit.color = {0.202, 0, 0, 1};
        menuExit.order = 10;

        // Primera diapositiva

        auto& intro1Story = canvas.createText();
        intro1Story.font = regularFont;
        intro1Story.content = u8"Despertaron, se han apoderado de todo.\n"
                              u8"Busca el destello, busca la respuesta.\n"
                              u8"Solo queda uno, todos son uno, tiempo.\n"
                              u8"Ve por los cuatro destellos...";
        intro1Story.position = {120, 300};
        intro1Story.size = 75.0f;
        intro1Story.color = {0.402, 0, 0, 1};
        intro1Story.order = 10;
        intro1Story.visible = false;

        auto& intro1Hint = canvas.createText();
        intro1Hint.font = regularFont;
        intro1Hint.content = "ENTER/A para continuar";
        intro1Hint.position = {120, 980};
        intro1Hint.size = 28.0f;
        intro1Hint.color = {0.2, 0, 0, 1.00f};
        intro1Hint.order = 10;
        intro1Hint.visible = false;

        // Segunda diapositiva

        auto& intro2Story = canvas.createText();
        intro2Story.font = regularFont;
        intro2Story.content = u8"WASD/Stick izq. -> Moverse.\n"
                              u8"Mouse/Stick der. -> Ver.\n"
                              u8"Q/Y -> Lámpara.\n"
                              u8"E/A -> Interactuar.\n"
                              u8"Shift/B -> Correr.";
        intro2Story.position = {120, 300};
        intro2Story.size = 75.0f;
        intro2Story.color = {0.402, 0, 0, 1};
        intro2Story.order = 10;
        intro2Story.visible = false;

        auto& intro2Hint = canvas.createText();
        intro2Hint.font = regularFont;
        intro2Hint.content = "ENTER/A para jugar";
        intro2Hint.position = {120, 980};
        intro2Hint.size = 28.0f;
        intro2Hint.color = {0.2, 0, 0, 1.00f};
        intro2Hint.order = 10;
        intro2Hint.visible = false;

        // Controlador

        std::vector<std::vector<UI::Element*>> pages = {{&menuTitle, &menuPlay, &menuExit},
                                                        {&intro1Story, &intro1Hint},
                                                        {&intro2Story, &intro2Hint}};

        auto* controller = scene.createObject("Menu Controller");

        controller->addComponent(createMainMenuController(app, std::move(pages)));
    }

    const SceneRegistration registration("MainMenuScene", build);
}
