#pragma once

#include "game/GameAssets.h"
#include "scene/Component.h"
#include "ui/Canvas.h"

class Application;

class GameHud final : public Component {
public:
    GameHud(Application& app, const std::filesystem::path& assets, int maximumHealth = GameAssets::InitialHealth);
    static GameHud* find(Scene& scene);
    void setHealth(int value);
    void setCollected(int value);
    int health() const { return health_; }
    int maximumHealth() const { return maximumHealth_; }
    int collected() const { return collected_; }
    void showInteraction(bool visible);
    void setInteractionText(std::string text);
    bool interactionVisible() const { return interaction_->visible; }
    void showNotice(std::string text, float seconds = 2.5f);
    
private:
    void onUpdate(float deltaTime) override;
    int maximumHealth_, health_, collected_ = 0;
    std::vector<UI::Image*> healthIcons_, objectIcons_;
    UI::Text* progress_ = nullptr;
    UI::Text* interaction_ = nullptr;
    UI::Text* notice_ = nullptr;
    float noticeRemaining_ = 0;
};
