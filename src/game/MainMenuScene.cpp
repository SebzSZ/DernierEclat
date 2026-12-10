
#include <filesystem>
#include <memory>
#include <utility>
#include <vector>

#include "core/Application.h"
#include "game/GameAssets.h"
#include "scene/SceneRegistry.h"

std::unique_ptr<Component> createMainMenuController(Application& app,
                                                    std::vector<std::vector<UI::Element*>> pages);

namespace {
    void build(Application& app, const std::filesystem::path& assets) {
        auto& scene = app.scene();
        auto& canvas = scene.canvas();

        auto regularFont = app.fonts().load(assets / GameAssets::Font);
        auto titleFont = app.fonts().load(assets / GameAssets::TitleFont);

        // Menú principal
        auto& menuBackground = canvas.createImage();
        menuBackground.texture = app.textures().load(assets / GameAssets::Menu);
        menuBackground.position = {0, 0};
        menuBackground.size = {1920, 1080};
        menuBackground.color = {1, 1, 1, 0.75};
        menuBackground.order = -100;

        auto& menuTitle = canvas.createText();
        menuTitle.font = titleFont;
        menuTitle.content = u8"Dernier Éclat";
        menuTitle.position = {500, 180};
        menuTitle.size = 300.0f;
        menuTitle.color = {0.1, 0, 0, 1.00f};
        menuTitle.order = 10;

        auto& menuPlay = canvas.createText();
        menuPlay.font = regularFont;
        menuPlay.content = "Presiona ENTER para comenzar";
        menuPlay.position = {190, 660};
        menuPlay.size = 50.0f;
        menuPlay.color = {0.202, 0, 0, 1};
        menuPlay.order = 10;

        auto& menuExit = canvas.createText();
        menuExit.font = regularFont;
        menuExit.content = "ESC para salir";
        menuExit.position = {190, 840};
        menuExit.size = 50.0f;
        menuExit.color = {0.202, 0, 0, 1};
        menuExit.order = 10;

        // Primera diapositiva

        auto& intro1Background = canvas.createImage();
        intro1Background.texture = app.textures().load(assets / GameAssets::Intro1);
        intro1Background.position = {0, 0};
        intro1Background.size = {1920, 1080};
        intro1Background.color = {1, 1, 1, 1};
        intro1Background.order = -100;
        intro1Background.visible = false;

        auto& intro1Story = canvas.createText();
        intro1Story.font = regularFont;
        intro1Story.content = u8"Despertaste en un lugar desconocido.\n"
                              u8"No recuerdas cómo llegaste hasta aquí.";
        intro1Story.position = {120, 700};
        intro1Story.size = 42.0f;
        intro1Story.color = {1, 1, 1, 1};
        intro1Story.order = 10;
        intro1Story.visible = false;

        auto& intro1Hint = canvas.createText();
        intro1Hint.font = regularFont;
        intro1Hint.content = "ENTER para continuar";
        intro1Hint.position = {120, 980};
        intro1Hint.size = 28.0f;
        intro1Hint.color = {1, 1, 1, 1};
        intro1Hint.order = 10;
        intro1Hint.visible = false;

        // Segunda diapositiva

        auto& intro2Background = canvas.createImage();
        intro2Background.texture = app.textures().load(assets / GameAssets::Intro2);
        intro2Background.position = {0, 0};
        intro2Background.size = {1920, 1080};
        intro2Background.color = {1, 1, 1, 1};
        intro2Background.order = -100;
        intro2Background.visible = false;

        auto& intro2Story = canvas.createText();
        intro2Story.font = regularFont;
        intro2Story.content = u8"Cinco fragmentos pueden abrir la salida.\n"
                              u8"Encuéntralos antes de que sea demasiado tarde.";
        intro2Story.position = {120, 700};
        intro2Story.size = 42.0f;
        intro2Story.color = {1, 1, 1, 1};
        intro2Story.order = 10;
        intro2Story.visible = false;

        auto& intro2Hint = canvas.createText();
        intro2Hint.font = regularFont;
        intro2Hint.content = "ENTER para jugar";
        intro2Hint.position = {120, 980};
        intro2Hint.size = 28.0f;
        intro2Hint.color = {1, 1, 1, 1};
        intro2Hint.order = 10;
        intro2Hint.visible = false;

        // Controlador

        std::vector<std::vector<UI::Element*>> pages = {{&menuBackground, &menuTitle, &menuPlay, &menuExit},
                                                        {&intro1Background, &intro1Story, &intro1Hint},
                                                        {&intro2Background, &intro2Story, &intro2Hint}};

        auto* controller = scene.createObject("Menu Controller");

        controller->addComponent(createMainMenuController(app, std::move(pages)));
    }

    const SceneRegistration registration("MainMenuScene", build);
}
