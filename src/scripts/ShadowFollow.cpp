#include "components/DirectionalLight.h"
#include "scene/Scene.h"

namespace {
    class ShadowFollow final : public Component {
    public:
        explicit ShadowFollow(GameObject::ID target) : target_(target) {}

    private:
        GameObject::ID target_;

        // Seguimiento del centro del mapa de sombras direccional.
        void onUpdate(float) override {
            auto* target = object().scene().find(target_);

            auto* light = object().getComponent<DirectionalLight>();

            if (!target || !light)
                return;

            light->shadows.center = target->transform().worldPosition();
        }
    };
}

void attachShadowFollow(GameObject& object, GameObject::ID target) {
    object.addComponent<ShadowFollow>(target);
}
