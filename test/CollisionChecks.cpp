#include "CollisionChecks.h"

#include <array>
#include <cstdint>
#include <iostream>
#include <memory>
#include <utility>
#include "components/Collider.h"
#include "components/Material.h"
#include "components/MeshRenderer.h"
#include "core/Application.h"

namespace {
    struct Counter {
        std::array<unsigned, 3> phases{};
        std::uint64_t lastPresentFrame = 0;
        unsigned duplicates = 0;
    };
    struct State {
        GameObject::ID probe = 0, target = 0;
        Counter counts[2][2]; // lado, sólido/trigger
        bool destroyOnEnter = false;
    };

    class Observe final : public Component {
    public:
        Observe(std::shared_ptr<State> state, int side) : state_(std::move(state)), side_(side) {}
    private:
        void onCollision(CollisionPhase phase, std::uint64_t other, const Contact&) override {
            record(false, phase, other);
        }
        void onTrigger(CollisionPhase phase, std::uint64_t other) override { record(true, phase, other); }
        void record(bool trigger, CollisionPhase phase, GameObject::ID other) {
            if (other != (side_ == 0 ? state_->target : state_->probe)) return;
            auto& counter = state_->counts[side_][trigger ? 1 : 0];
            ++counter.phases[static_cast<std::size_t>(phase)];
            if (phase != CollisionPhase::Exit) {
                const auto frame = object().scene().collisions().frameNumber();
                if (counter.lastPresentFrame == frame) ++counter.duplicates;
                counter.lastPresentFrame = frame;
            }
            if (phase != CollisionPhase::Stay)
                std::cout << "[B3] " << (side_ == 0 ? "cubo" : "esfera")
                          << (trigger ? " Trigger " : " Collision ")
                          << (phase == CollisionPhase::Enter ? "Enter" : "Exit")
                          << " otro=" << other << '\n';
            if (side_ == 1 && phase == CollisionPhase::Enter && state_->destroyOnEnter) {
                state_->destroyOnEnter = false;
                std::cout << "[B3] Esfera solicita destruccion desde su callback.\n";
                object().scene().destroyObject(&object());
            }
        }
        std::shared_ptr<State> state_;
        int side_;
    };

    class Controls final : public Component {
    public:
        Controls(Input& input, std::shared_ptr<State> state, std::shared_ptr<ShaderProgram> shader,
                 std::shared_ptr<Mesh> sphere)
            : input_(input), state_(std::move(state)), shader_(std::move(shader)), sphere_(std::move(sphere)) {}
    private:
        void onStart() override {
            std::cout << "\n[B3] I: superponer cubo/esfera. O: separar. T: cambiar trigger.\n"
                      << "K: habilitar collider esfera. L: activar objeto esfera.\n"
                      << "B: armar destruccion al entrar. N: recrear esfera destruida. H: contadores/consulta.\n"
                      << "Stay se cuenta sin imprimir cada frame; los controles anteriores siguen disponibles.\n";
        }
        void onUpdate(float) override {
            if (!input_.isFocused()) return;
            auto& scene = object().scene();
            auto* probe = scene.find(state_->probe);
            auto* target = scene.find(state_->target);
            if (input_.isKeyPressed(GLFW_KEY_I) && probe && target)
                probe->transform().setPosition(target->transform().position());
            if (input_.isKeyPressed(GLFW_KEY_O) && probe) probe->transform().setPosition({3, 1, 0});
            if (input_.isKeyPressed(GLFW_KEY_T) && target) {
                auto& collider = *target->getComponent<Collider>();
                collider.setTrigger(!collider.isTrigger());
                std::cout << "[B3] isTrigger=" << collider.isTrigger() << '\n';
            }
            if (input_.isKeyPressed(GLFW_KEY_K) && target) {
                auto& collider = *target->getComponent<Collider>();
                collider.setEnabled(!collider.isEnabled());
                std::cout << "[B3] Collider habilitado=" << collider.isEnabled() << '\n';
            }
            if (input_.isKeyPressed(GLFW_KEY_L) && target) {
                target->setActive(!target->isActive());
                std::cout << "[B3] Objeto activo=" << target->isActive() << '\n';
            }
            if (input_.isKeyPressed(GLFW_KEY_B)) {
                state_->destroyOnEnter = true;
                std::cout << "[B3] Destruccion armada para el proximo Enter de la esfera.\n";
            }
            if (input_.isKeyPressed(GLFW_KEY_N) && !target) {
                auto* created = scene.createObject("Esfera recreada B3");
                created->transform().setPosition({0, 1, 2});
                created->addComponent<MeshRenderer>(sphere_);
                created->addComponent<Material>(shader_, glm::vec3(0.7f), ShadingModel::BlinnPhong);
                created->addComponent<Collider>(ColliderType::SBB, GeometryScope::Self);
                state_->target = created->id();
                created->addComponent<Observe>(state_, 1);
                for (auto& side : state_->counts) for (auto& counter : side) counter = Counter{};
                std::cout << "[B3] Esfera nueva ID=" << created->id() << "; participa desde el siguiente frame.\n";
            }
            if (input_.isKeyPressed(GLFW_KEY_H)) report();
        }
        void report() {
            auto& system = object().scene().collisions();
            const auto view = system.snapshot();
            const bool overlap = system.intersects(view, state_->probe, state_->target);
            const auto detail = system.contact(view, state_->probe, state_->target);
            std::cout << "[B3] Consulta actual intersecta=" << overlap
                      << " estado=" << static_cast<int>(detail.state)
                      << " profundidad=" << detail.depth << " (Separated=0 Touching=1 Penetrating=2)\n";
            for (int side = 0; side < 2; ++side) for (int kind = 0; kind < 2; ++kind) {
                const auto& c = state_->counts[side][kind];
                std::cout << "[B3] " << (side == 0 ? "cubo " : "esfera ") << (kind ? "Trigger" : "Collision")
                          << " Enter=" << c.phases[0] << " Stay=" << c.phases[1] << " Exit=" << c.phases[2]
                          << " duplicados=" << c.duplicates << '\n';
            }
            std::cout << "[B3] Contadores hasta el despacho anterior; consulta de geometria actual sin eventos.\n";
        }
        Input& input_;
        std::shared_ptr<State> state_;
        std::shared_ptr<ShaderProgram> shader_;
        std::shared_ptr<Mesh> sphere_;
    };
}

void addCollisionChecks(Application& app, GameObject& probe, GameObject& target,
                        std::shared_ptr<ShaderProgram> shader, std::shared_ptr<Mesh> sphere) {
    const auto state = std::make_shared<State>();
    state->probe = probe.id();
    state->target = target.id();
    probe.addComponent<Observe>(state, 0);
    target.addComponent<Observe>(state, 1);
    app.scene().createObject("Controles temporales B3")->addComponent<Controls>(
        app.input(), state, std::move(shader), std::move(sphere));
}
