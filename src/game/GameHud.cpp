#include <algorithm>
#include <stdexcept>

#include "game/GameHud.h"
#include "game/ScreenUI.h"

GameHud::GameHud(Application& app, const std::filesystem::path& assets, int maximumHealth)
    : maximumHealth_(maximumHealth), health_(maximumHealth) {
    if (maximumHealth < 1) throw std::invalid_argument("[GameHud] La vida máxima debe ser positiva.");
    auto& canvas = app.scene().canvas();
    auto health = app.textures().load(assets / GameAssets::Health);
    auto object = app.textures().load(assets / GameAssets::Object);
    const auto icons = [&](int count, float y, const std::shared_ptr<Texture2D>& texture,
                           std::vector<UI::Image*>& destination) {
        for (int i = 0; i < count; ++i) {
            auto& image = canvas.createImage();
            image.texture = texture;
            image.position = {60.0f + i * 66.0f, y};
            image.size = {50, 50};
            image.order = 5;
            destination.push_back(&image);
        }
    };
    ScreenUI::text(app, assets, "Vida", {60, 32}, 27);
    icons(maximumHealth_, 76, health, healthIcons_);
    ScreenUI::text(app, assets, "Fragmentos", {60, 150}, 27);
    icons(GameAssets::MaxObjects, 194, object, objectIcons_);
    progress_ = &ScreenUI::text(app, assets, "", {60, 262}, 30);
    interaction_ = &ScreenUI::text(app, assets, "E para interactuar", {650, 900}, 34);
    interaction_->visible = false;
    notice_ = &ScreenUI::text(app, assets, "", {580, 110}, 34, 20);
    notice_->color = {1, 0.82f, 0.3f, 1};
    notice_->visible = false;
    setHealth(maximumHealth_);
    setCollected(0);
}
GameHud* GameHud::find(Scene& scene) {
    for (const auto& object : scene.objects()) {
        if (object->isPendingDestroy()) continue;
        if (auto* hud = object->getComponent<GameHud>()) return hud;
    }
    return nullptr;
}
void GameHud::setHealth(int value) {
    health_ = std::clamp(value, 0, maximumHealth_);
    for (std::size_t i = 0; i < healthIcons_.size(); ++i)
        healthIcons_[i]->color = {1.0f, 0.25f, 0.3f, i < static_cast<std::size_t>(health_) ? 1.0f : 0.18f};
}
void GameHud::setCollected(int value) {
    collected_ = std::clamp(value, 0, GameAssets::MaxObjects);
    for (std::size_t i = 0; i < objectIcons_.size(); ++i)
        objectIcons_[i]->color = {0.3f, 0.85f, 1.0f, i < static_cast<std::size_t>(collected_) ? 1.0f : 0.18f};
    progress_->content =
        "Progreso: " + std::to_string(collected_) + " / " + std::to_string(GameAssets::MaxObjects);
}
void GameHud::showInteraction(bool visible) {
    interaction_->visible = visible;
}
void GameHud::setInteractionText(std::string text) {
    interaction_->content = std::move(text);
}
void GameHud::showNotice(std::string text, float seconds) {
    notice_->content = std::move(text);
    noticeRemaining_ = std::max(seconds, 0.0f);
    notice_->visible = noticeRemaining_ > 0;
}
void GameHud::onUpdate(float dt) {
    if (noticeRemaining_ <= 0) return;
    noticeRemaining_ = std::max(0.0f, noticeRemaining_ - dt);
    notice_->visible = noticeRemaining_ > 0;
}
