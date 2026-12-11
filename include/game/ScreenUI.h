#pragma once

#include "core/Application.h"
#include "game/GameAssets.h"

namespace ScreenUI {

    // Creación de etiquetas.
    inline UI::Text& text(Application& app, const std::filesystem::path& assets, std::string content,
                          glm::vec2 position, float size, int order = 10) {
        auto& label = app.scene().canvas().createText();
        label.font = app.fonts().load(assets / GameAssets::Font);
        label.content = std::move(content);
        label.position = position;
        label.size = size;
        label.color = {0.3f, 0.0f, 0.0f, 1.0f};
        label.order = order;
        return label;
    }

    // Fondo de pantalla.
    inline UI::Image& background(Application& app, const std::filesystem::path& assets,
                                 glm::vec4 color = glm::vec4(0.12f, 0.15f, 0.2f, 1)) {
        auto& image = app.scene().canvas().createImage();
        image.texture = app.textures().load(assets / GameAssets::Background);
        image.size = {UI::Canvas::Width, UI::Canvas::Height};
        image.color = color;
        image.order = -100;
        return image;
    }

    // Controles compartidos por las escenas de resultado.
    class ResultControls final : public Component {
    public:
        explicit ResultControls(Application& app) : app_(app) {}

    private:
        void onUpdate(float) override {
            if (app_.input().isKeyPressed(GLFW_KEY_R) ||
                app_.input().isGamepadButtonPressed(GLFW_GAMEPAD_BUTTON_A))
                app_.changeScene("GameScene");
        }
        Application& app_;
    };
}
