#include <algorithm>
#include <stdexcept>

#include "game/GameHud.h"
#include "game/LabyrinthConfig.h"
#include "game/ScreenUI.h"

GameHud::GameHud(Application& app, const std::filesystem::path& assets, int maximumHealth)
    : maximumHealth_(maximumHealth), health_(maximumHealth) {
    if (maximumHealth < 1)
        throw std::invalid_argument("[GameHud] La vida máxima debe ser positiva.");

    // Carga de iconos y creación de elementos del HUD.
    auto& canvas = app.scene().canvas();
    const auto icon = [&](const char* file) {
        if (std::filesystem::exists(assets / file))
            return app.textures().load(assets / file);
        const unsigned char white[] = {255, 255, 255, 255};
        return std::make_shared<Texture2D>(1, 1, white, TextureColorSpace::sRGB);
    };
    auto health = icon(GameAssets::Health);
    auto object = icon(GameAssets::Object);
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

    // Indicadores de vida y fragmentos.
    ScreenUI::text(app, assets, "Vida", {60, 32}, 27);
    icons(maximumHealth_, 76, health, healthIcons_);
    ScreenUI::text(app, assets, "Fragmentos", {60, 150}, 27);
    icons(GameAssets::MaxObjects, 194, object, objectIcons_);

    // Contadores numéricos de progreso y stamina.
    progress_ = &ScreenUI::text(app, assets, "", {60, 262}, 30);
    stamina_ = &ScreenUI::text(app, assets, "", {60, 315}, 30);
    auto numericFont = app.fonts().load(assets / GameAssets::NumericFont);
    progress_->font = numericFont;
    stamina_->font = numericFont;

    // Indicador de interacción y avisos temporales.
    interaction_ = &ScreenUI::text(app, assets, "E para interactuar", {650, 900}, 34);
    interaction_->visible = false;
    notice_ = &ScreenUI::text(app, assets, "", {580, 110}, 34, 20);
    notice_->color = {1, 0.82f, 0.3f, 1};
    notice_->visible = false;

    // Valores iniciales.
    setHealth(maximumHealth_);
    setCollected(0);
    setStamina(LabyrinthConfig::MaxStamina);
}

// Localización del HUD de la escena.
GameHud* GameHud::find(Scene& scene) {
    for (const auto& object : scene.objects()) {
        if (object->isPendingDestroy())
            continue;
        if (auto* hud = object->getComponent<GameHud>())
            return hud;
    }
    return nullptr;
}

// Actualización de los indicadores.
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
void GameHud::setStamina(int value) {
    const int maximum = LabyrinthConfig::MaxStamina;
    value = std::clamp(value, 0, maximum);
    const auto content = "Stamina: " + std::to_string(value) + " / " + std::to_string(maximum);
    if (stamina_->content != content)
        stamina_->content = content;
}

// Mensajes de interacción.
void GameHud::showInteraction(bool visible) {
    interaction_->visible = visible;
}
void GameHud::setInteractionText(std::string text) {
    interaction_->content = std::move(text);
}

// Avisos temporales.
void GameHud::showNotice(std::string text, float seconds) {
    notice_->content = std::move(text);
    noticeRemaining_ = std::max(seconds, 0.0f);
    notice_->visible = noticeRemaining_ > 0;
}
void GameHud::onUpdate(float dt) {
    if (noticeRemaining_ <= 0)
        return;
    noticeRemaining_ = std::max(0.0f, noticeRemaining_ - dt);
    notice_->visible = noticeRemaining_ > 0;
}
