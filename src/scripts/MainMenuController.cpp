#include <memory>
#include <utility>
#include <vector>

#include "core/Application.h"
#include "ui/Canvas.h"

namespace {
    using Page = std::vector<UI::Element*>;

    class MainMenuController final : public Component {
    public:
        MainMenuController(Application& app, std::vector<Page> pages) : app_(app), pages_(std::move(pages)) {}

    protected:
        void onStart() override { showPage(0); }

        // Avance de las pantallas de introducción con Enter.
        void onUpdate(float) override {
            if (!app_.input().isKeyPressed(GLFW_KEY_ENTER) &&
                !app_.input().isGamepadButtonPressed(GLFW_GAMEPAD_BUTTON_A))
                return;

            if (currentPage_ + 1 < pages_.size())
                showPage(currentPage_ + 1);
            else
                app_.changeScene("GameScene");
        }

    private:
        Application& app_;
        std::vector<Page> pages_;
        std::size_t currentPage_ = 0;

        // Visibilidad de la página actual.
        void showPage(std::size_t index) {
            currentPage_ = index;

            for (std::size_t i = 0; i < pages_.size(); ++i) {
                for (auto* element : pages_[i]) {
                    element->visible = (i == currentPage_);
                }
            }
        }
    };
}

std::unique_ptr<Component> createMainMenuController(Application& app,
                                                    std::vector<std::vector<UI::Element*>> pages) {
    return std::make_unique<MainMenuController>(app, std::move(pages));
}
