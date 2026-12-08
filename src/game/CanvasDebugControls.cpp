#include "core/Application.h"
#include "game/GameHud.h"
#include "game/ScreenUI.h"

namespace {
class CanvasDebugControls final : public Component {
    public:
        CanvasDebugControls(Application& app, GameHud& hud) : app_(app), hud_(hud) {}
    private:
        void onUpdate(float) override {
            auto& input = app_.input();
            if (input.isKeyPressed(GLFW_KEY_F1)) hud_.setHealth(hud_.health() - 1);
            if (input.isKeyPressed(GLFW_KEY_F2)) hud_.setHealth(hud_.health() + 1);
            if (input.isKeyPressed(GLFW_KEY_F3)) hud_.setCollected(hud_.collected() - 1);
            if (input.isKeyPressed(GLFW_KEY_F4)) hud_.setCollected(hud_.collected() + 1);
            if (input.isKeyPressed(GLFW_KEY_F5)) hud_.showInteraction(!hud_.interactionVisible());
            if (input.isKeyPressed(GLFW_KEY_F6)) hud_.showNotice(u8"Aviso temporal: el resplandor continúa.");
            if (input.isKeyPressed(GLFW_KEY_F7)) app_.changeScene("VictoryScene");
            if (input.isKeyPressed(GLFW_KEY_F8)) app_.changeScene("DefeatScene");
            if (input.isKeyPressed(GLFW_KEY_F9)) app_.restartScene();
        }
        Application& app_;
        GameHud& hud_;
    };
    }
    void attachCanvasDebugControls(Application& app, GameObject& owner, GameHud& hud,
                                const std::filesystem::path& assets) {
        owner.addComponent<CanvasDebugControls>(app, hud);
        ScreenUI::text(app, assets,
            "F1/F2 vida -/+    F3/F4 objetos -/+    F5 interacción    F6 aviso\n"
            "F7 victoria    F8 derrota    F9 reiniciar    F12 colliders    ESC salir",
            {60,982}, 24);
}
