#include <array>

#include "game/ScreenUI.h"
#include "scene/SceneRegistry.h"

namespace {
    class IntroControls final : public Component {
    public:
        IntroControls(Application& app, UI::Image& background, UI::Text& title,
                    UI::Text& story, UI::Text& hint, const std::filesystem::path& assets)
            : app_(app), background_(background), title_(title), story_(story), hint_(hint),
            slides_{{app.textures().load(assets / GameAssets::Intro1),
                    app.textures().load(assets / GameAssets::Intro2)}} {}
    private:
        void onUpdate(float) override {
            if (app_.input().isKeyPressed(GLFW_KEY_ESCAPE)) app_.quit();
            if (!app_.input().isKeyPressed(GLFW_KEY_ENTER)) return;
            if (step_ == slides_.size()) { app_.changeScene("GameScene"); return; }
            background_.texture = slides_[step_];
            title_.content = step_ == 0 ? u8"Un mundo sin luz" : u8"El último resplandor";
            title_.size = 66;
            story_.content = step_ == 0
                ? u8"Entre las ruinas persiste un eco del pasado.\nUna viajera busca la luz que aún permanece."
                : u8"Cinco fragmentos aguardan su regreso.\nReúnelos y conserva tu último resplandor.";
            hint_.content = step_ == 0 ? u8"Presiona ENTER para continuar" : u8"Presiona ENTER para jugar";
            ++step_;
        }
        Application& app_;
        UI::Image& background_;
        UI::Text& title_;
        UI::Text& story_;
        UI::Text& hint_;
        std::array<std::shared_ptr<Texture2D>, 2> slides_;
        std::size_t step_ = 0;
    };
    void build(Application& app, const std::filesystem::path& assets) {
        auto& background = ScreenUI::background(app, assets, GameAssets::Menu);
        auto& title = ScreenUI::text(app, assets, u8"Dernier Éclat", {180,230}, 100);
        title.color = {1,0.82f,0.4f,1};
        auto& story = ScreenUI::text(app, assets, u8"El último resplandor", {190,440}, 40);
        auto& hint = ScreenUI::text(app, assets, u8"Presiona ENTER para comenzar", {190,760}, 38);
        ScreenUI::text(app, assets, u8"ESC para salir", {190,840}, 28);
        app.scene().createObject("Introducción")->addComponent<IntroControls>(app, background, title, story, hint, assets);
    }
    const SceneRegistration registration("MainMenuScene", build);
}
