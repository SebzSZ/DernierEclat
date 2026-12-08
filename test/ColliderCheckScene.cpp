// Opcional y temporal. Destino: test/ColliderCheckScene.cpp.
// No registra comportamiento global ni añade mensajes a las escenas existentes.
#include <iomanip>
#include <iostream>
#include <memory>
#include <type_traits>
#include <vector>

#include "components/Camera.h"
#include "components/Collider.h"
#include "components/DirectionalLight.h"
#include "components/Material.h"
#include "components/MeshRenderer.h"
#include "core/Application.h"
#include "graphics/Primitives.h"
#include "scene/SceneRegistry.h"
#include "CollisionChecks.h"

namespace {
    void vector(const glm::vec3& v) {
        std::cout << '(' << v.x << ", " << v.y << ", " << v.z << ')';
    }

    void print(const WorldVolume& volume) {
        std::visit([](const auto& shape) {
            using T = std::decay_t<decltype(shape)>;
            if constexpr (std::is_same_v<T, AABB>) {
                std::cout << "AABB min="; vector(shape.min);
                std::cout << " max="; vector(shape.max);
            } else {
                std::cout << (std::is_same_v<T, SBB> ? "SBB centro=" : "OBB centro=");
                vector(shape.center);
                if constexpr (std::is_same_v<T, SBB>) std::cout << " radio=" << shape.radius;
                else {
                    std::cout << " semiext="; vector(shape.halfExtents);
                    const auto& q = shape.orientation;
                    std::cout << " q(wxyz)=(" << q.w << ',' << q.x << ',' << q.y << ',' << q.z << ')';
                }
            }
            std::cout << '\n';
        }, volume);
    }

    void snapshot(GameObject& object, bool previews = false) {
        auto& collider = *object.getComponent<Collider>();
        const auto local = collider.localBounds();
        std::cout << "\n[" << object.name() << "] local: "; print(local.box);
        std::cout << "  esfera local: "; print(local.sphere);
        std::cout << "  mundo: "; print(collider.worldVolume());
        if (previews) {
            for (const auto type : {ColliderType::AABB, ColliderType::SBB, ColliderType::OBB}) {
                std::cout << "  preview: "; print(collider.previewAutomatic(type));
            }
            std::cout << "  tipo conservado=" << static_cast<int>(collider.type()) << " (AABB=0, SBB=1, OBB=2)\n";
        }
    }

    bool same(const GeometryBounds& a, const GeometryBounds& b) {
        return a.box.min == b.box.min && a.box.max == b.box.max &&
               a.sphere.center == b.sphere.center && a.sphere.radius == b.sphere.radius;
    }

    class CheckControls final : public Component {
    public:
        CheckControls(Input& input, GameObject& probe, GameObject& group,
                      GameObject& branch, GameObject& cut, GameObject& character,
                      std::vector<GameObject*> examples)
            : input_(input), probe_(probe), group_(group), branch_(branch), cut_(cut),
              character_(character) {
            for (auto* example : examples) examples_.push_back(example->id());
        }


    private:
        void onStart() override {
            initial_ = character_.getComponent<Collider>()->localBounds();
            std::cout << std::fixed << std::setprecision(5)
                      << "\nBloque 2: P imprime; F1 traslada cubo; F2 rota; F3 escala reflejada;\n"
                      << "F4 mueve hijo; F5 habilita/deshabilita collider de corte; F6 reparenta hijo;\n"
                      << "F9 shear; F10 restaura cubo; F12 colliders. Flechas: Irelia. WASD + boton derecho: camara.\n";
            all();
            try {
                group_.getComponent<Collider>()->previewAutomatic(ColliderType::AABB, GeometryScope::Self);
                std::cout << "ERROR: Self del grupo vacio debio diagnosticarse.\n";
            } catch (const std::runtime_error& error) {
                std::cout << "Diagnostico esperado (Self sin MeshRenderer): " << error.what() << '\n';
            }
        }

        void all() {
            for (auto id : examples_)
                if (auto* example = object().scene().find(id)) snapshot(*example);
            snapshot(probe_, true);
            snapshot(group_);
            snapshot(character_, true);
        }

        void onUpdate(float dt) override {
            elapsed_ += dt;
            if (!reported_ && elapsed_ >= 3.0f) {
                std::cout << "\nReferencia de Irelia tras 3 segundos: "
                          << (same(initial_, character_.getComponent<Collider>()->localBounds())
                              ? "ESTABLE" : "CAMBIO INESPERADO") << '\n';
                reported_ = true;
            }
            if (!input_.isFocused()) return;
            if (input_.isKeyPressed(GLFW_KEY_P)) all();
            if (input_.isKeyPressed(GLFW_KEY_F1)) {
                probe_.transform().translate({1, 0, 0}); snapshot(probe_, true);
            }
            if (input_.isKeyPressed(GLFW_KEY_F2)) {
                probe_.transform().setRotation(glm::vec3(0, 45, 0)); snapshot(probe_, true);
            }
            if (input_.isKeyPressed(GLFW_KEY_F3)) {
                probe_.transform().setScale({-2, 1, 3}); snapshot(probe_, true);
            }
            if (input_.isKeyPressed(GLFW_KEY_F4)) {
                moved_ = !moved_;
                branch_.transform().setPosition({moved_ ? 4.0f : 2.0f, 0, 0}); snapshot(group_);
            }
            if (input_.isKeyPressed(GLFW_KEY_F5)) {
                auto& cut = *cut_.getComponent<Collider>();
                cut.setEnabled(!cut.isEnabled());
                std::cout << "Collider de corte habilitado=" << cut.isEnabled() << '\n'; snapshot(group_);
            }
            if (input_.isKeyPressed(GLFW_KEY_F6)) {
                branch_.setParent(branch_.parent() ? nullptr : &group_); snapshot(group_);
            }
            if (input_.isKeyPressed(GLFW_KEY_F9)) {
                glm::mat4 shear(1.0f);
                shear[1][0] = 0.5f;
                shear[3] = glm::vec4(3, 1, 0, 1);
                probe_.transform().setLocalMatrix(shear); snapshot(probe_, true);
            }
            if (input_.isKeyPressed(GLFW_KEY_F10)) {
                probe_.transform().setPosition({3, 1, 0});
                probe_.transform().setRotation(glm::vec3(0));
                probe_.transform().setScale(1.0f); snapshot(probe_, true);
            }
        }

        Input& input_;
        GameObject& probe_;
        GameObject& group_;
        GameObject& branch_;
        GameObject& cut_;
        GameObject& character_;
        std::vector<GameObject::ID> examples_;
        GeometryBounds initial_{};
        float elapsed_ = 0;
        bool reported_ = false, moved_ = false;
    };

    void build(Application& app, const std::filesystem::path& assets) {
        auto& scene = app.scene();
        auto shader = std::make_shared<ShaderProgram>(assets / "shaders/lit.vert", assets / "shaders/lit.frag");
        auto cube = std::make_shared<Mesh>(Primitives::create(PrimitiveType::Cube));
        auto sphere = std::make_shared<Mesh>(Primitives::create(PrimitiveType::Sphere));
        const auto visible = [&](const char* name, std::shared_ptr<Mesh> mesh, const glm::vec3& position) {
            auto* obj = scene.createObject(name);
            obj->transform().setPosition(position);
            obj->addComponent<MeshRenderer>(std::move(mesh));
            obj->addComponent<Material>(shader, glm::vec3(0.7f), ShadingModel::BlinnPhong);
            return obj;
        };

        auto* sun = scene.createObject("Sun");
        sun->transform().setRotation(glm::vec3(-55, -35, 0));
        sun->addComponent<DirectionalLight>();
        auto* camera = scene.createObject("Camera");
        camera->transform().setPosition({7, 5, 11});
        camera->transform().setRotation(glm::vec3(-20, 32, 0));
        camera->addComponent<Camera>(60, 0.1f, 100);
        app.addBehavior(*camera, "FreeCameraController");
        app.setActiveCamera(camera->id());

        auto* probe = visible("Cubo Self OBB", cube, {3, 1, 0});
        probe->addComponent<Collider>(ColliderType::OBB, GeometryScope::Self);
        auto* ball = visible("Esfera Self SBB", sphere, {0, 1, 2});
        ball->addComponent<Collider>(ColliderType::SBB, GeometryScope::Self);
        auto shiftedData = Primitives::create(PrimitiveType::Cube);
        for (auto& vertex : shiftedData.vertices) vertex.position += glm::vec3(2, 0, 0);
        auto* shifted = visible("Cubo descentrado Self AABB",
            std::make_shared<Mesh>(std::move(shiftedData)), {3, 1, 3});
        shifted->addComponent<Collider>(ColliderType::AABB, GeometryScope::Self);
        auto* group = scene.createObject("Grupo Subtree AABB");
        group->transform().setPosition({0, 1, -3});
        group->addComponent<Collider>(ColliderType::AABB);
        auto* left = visible("Hijo izquierdo", cube, {-2, 0, 0}); left->setParent(group);
        auto* right = visible("Hijo derecho", cube, {2, 0, 0}); right->setParent(group);
        auto* cut = visible("Rama excluida", cube, {20, 0, 0}); cut->setParent(group);
        cut->addComponent<Collider>(ColliderType::OBB).setEnabled(false);

        auto* manualSphere = scene.createObject("Manual SBB invisible");
        manualSphere->transform().setPosition({0, 1, 4});
        manualSphere->addComponent<Collider>().setManualSBB({1, 0, 0}, 0.75f);
        auto* manualBox = scene.createObject("Manual AABB invisible");
        manualBox->addComponent<Collider>().setManualAABB({1, 2, 3}, {2, 1, 0.5f});
        auto* manualObb = scene.createObject("Manual OBB invisible");
        manualObb->addComponent<Collider>().setManualOBB({1, 2, 3}, {2, 1, 0.5f});

        auto model = app.models().load(assets / "models/character/IreliaRigAnimations.fbx");
        auto& character = model->instantiate(scene, "Irelia Player", shader);
        character.transform().setPosition({-3, 0, 0});
        character.transform().setScale(0.01f);
        character.addComponent<Collider>(ColliderType::OBB);
        app.addBehavior(character, "AnimatedCharacterController",
                        {{"speed", 3}, {"idleClip", 0}, {"moveClip", 1}, {"yawOffset", 180}});
        auto ruby = app.models().load(assets / "models/ruby/Ruby.fbx");
        auto& rigidModel = ruby->instantiate(scene, "Ruby multimalla Subtree AABB", shader);
        rigidModel.transform().setPosition({0, 0, -6});
        rigidModel.transform().setScale(0.01f);
        rigidModel.addComponent<Collider>(ColliderType::AABB);

        auto* floor = visible("Suelo visual", std::make_shared<Mesh>(Primitives::create(PrimitiveType::Plane)), {0, 0, 0});
        floor->transform().setScale({30, 1, 30});
        addCollisionChecks(app, *probe, *ball, shader, sphere);
        auto* checks = scene.createObject("Comprobacion temporal");
        checks->addComponent<CheckControls>(app.input(), *probe, *group, *right, *cut, character,
            std::vector<GameObject*>{ball, shifted, manualSphere, manualBox, manualObb, &rigidModel});
    }

    const SceneRegistration registration("ColliderCheckScene", build);
}
