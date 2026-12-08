#include "scene/Component.h"
#include "scene/GameObject.h"
#include "scene/Scene.h"

#include <cstdint>
#include <iostream>
#include <memory>

namespace {
    class Collectible final : public Component {
    public:
        explicit Collectible(GameObject::ID player) : player_(player) {}

    protected:
        void onTrigger(CollisionPhase phase, std::uint64_t other) override {
            if (phase != CollisionPhase::Enter || other != player_ || collected_) return;
            collected_ = true;
            std::cout << "[CollisionScene] Recogida: " << object().name() << '\n';
            object().scene().destroyObject(&object());
        }

    private:
        GameObject::ID player_;
        bool collected_ = false;
    };
}

std::unique_ptr<Component> createCollectibleComponent(GameObject::ID player) {
    return std::make_unique<Collectible>(player);
}
