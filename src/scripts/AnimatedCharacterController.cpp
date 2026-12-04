#include <cmath>
#include <limits>

#include "core/Input.h"
#include "components/Animator.h"
#include "scene/BehaviorRegistry.h"

namespace {
    class AnimatedCharacterController final : public Component {
    public:
        AnimatedCharacterController(Input& input,float speed,std::size_t idle,std::size_t moving,float yaw)
            : input_(input),speed_(speed),idle_(idle),moving_(moving),yawOffset_(yaw) {}
    private:
        void onStart() override {
            animator_=object().getComponent<Animator>();
            if (!animator_ || idle_>=animator_->clips().size() || moving_>=animator_->clips().size())
                throw std::runtime_error("[Character] Se requieren Animator y dos indices de clips validos.");
            if (idle_==moving_) throw std::runtime_error("[Character] Idle y movimiento deben ser clips distintos.");
            animator_->play(idle_);
        }
        void onUpdate(float dt) override {
            glm::vec3 direction(0);
            if(input_.isFocused()) {
                if(input_.isKeyDown(GLFW_KEY_UP)) direction.z-=1;
                if(input_.isKeyDown(GLFW_KEY_DOWN)) direction.z+=1;
                if(input_.isKeyDown(GLFW_KEY_LEFT)) direction.x-=1;
                if(input_.isKeyDown(GLFW_KEY_RIGHT)) direction.x+=1;
            }
            const bool moving=glm::dot(direction,direction)>0 && speed_>0;
            if(moving) {
                direction=glm::normalize(direction); // Diagonal sin aceleración.
                transform().translate(direction*speed_*dt);
                const float yaw=glm::degrees(std::atan2(-direction.x,-direction.z))+yawOffset_;
                transform().setRotation(glm::vec3(0,yaw,0));
            }
            animator_->play(moving?moving_:idle_,PlaybackMode::Loop);
        }
        Input& input_;
        float speed_;
        std::size_t idle_,moving_;
        float yawOffset_;
        Animator* animator_=nullptr; // Pertenece al mismo objeto, no se elimina individualmente.
    };
    std::unique_ptr<Component> create(BehaviorContext& context,const BehaviorParameters& p) {
        p.allowOnly({"speed","idleClip","moveClip","yawOffset"});
        const auto index=[](float v) {
            if(!std::isfinite(v) || v<0 || v>100000 || std::floor(v)!=v)
                throw std::invalid_argument("[Character] Indice de clip invalido.");
            return static_cast<std::size_t>(v);
        };
        const float speed=p.get("speed",3), yaw=p.get("yawOffset",0);
        if(!std::isfinite(speed) || speed<0 || !std::isfinite(yaw))
            throw std::invalid_argument("[Character] Velocidad/orientacion invalida.");
        return std::make_unique<AnimatedCharacterController>(
            context.input,speed,index(p.get("idleClip",0)),index(p.get("moveClip",1)),yaw);
    }
    const BehaviorRegistration registration("AnimatedCharacterController",create);
}
