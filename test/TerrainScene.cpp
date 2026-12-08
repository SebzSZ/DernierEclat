#include "core/Application.h"
#include "core/Input.h"
#include "components/Camera.h"
#include "components/DirectionalLight.h"
#include "components/PointLight.h"
#include "components/SpotLight.h"
#include "components/Material.h"
#include "components/MeshRenderer.h"
#include "graphics/Primitives.h"
#include "graphics/Terrain.h"
#include "graphics/TerrainSurface.h"
#include "scene/SceneRegistry.h"
#include <iostream>

namespace {
    class TerrainControls final : public Component {
    public:
        TerrainControls(Input& input, std::shared_ptr<TerrainSurface> detailed,
                        std::shared_ptr<TerrainSurface> plain)
            : input_(input), detailed_(std::move(detailed)), plain_(std::move(plain)) {}
    private:
        void onStart() override {
            std::cout << "[TerrainScene] T: repeticion 12/24; M: mapas si/no; G: dimensiones 24x24/32x16.\n"
                      << "Camara: WASD, boton derecho, Shift. F1/F2/F3 luces; F4/F5/F6 sombras; B filtrado.\n"
                      << "F1 conserva ambiente: apagar ademas F2/F3 para aislar AO.\n";
        }
        void onUpdate(float) override {
            if (!input_.isFocused()) return;
            auto& material = *object().getComponent<Material>();
            if (input_.isKeyPressed(GLFW_KEY_T)) {
                repeated_ = !repeated_;
                material.setTiling(glm::vec2(repeated_ ? 24 : 12));
            }
            if (input_.isKeyPressed(GLFW_KEY_M)) {
                details_ = !details_;
                material.setTerrainSurface(details_ ? detailed_ : plain_);
            }
            if (input_.isKeyPressed(GLFW_KEY_G)) {
                wide_ = !wide_;
                Terrain::setDimensions(object(), wide_ ? glm::vec2(32,16) : glm::vec2(24));
            }
        }
        Input& input_;
        std::shared_ptr<TerrainSurface> detailed_, plain_;
        bool repeated_ = false, details_ = true, wide_ = false;
    };

    void build(Application& app, const std::filesystem::path& assets) {
        auto& scene = app.scene();
        auto shader = std::make_shared<ShaderProgram>(assets / "shaders/lit.vert", assets / "shaders/lit.frag");
        auto terrainShader = Terrain::shader(assets);
        auto detailed = Terrain::provisionalSurface(app, assets, true);
        auto plain = Terrain::provisionalSurface(app, assets, false);
        auto& ground = Terrain::create(scene, "Terreno 24 x 24", {24,24}, terrainShader, detailed, {12,12});
        ground.addComponent<TerrainControls>(app.input(), detailed, plain);

        // Panel separado para comprobar dimensiones independientes y reutilización del recurso.
        auto& panel = Terrain::create(scene, "Panel 6 x 3", {6,3}, terrainShader, plain, {3,2});
        panel.transform().setPosition({0,0,16});
        auto mesh = std::make_shared<Mesh>(Primitives::create(PrimitiveType::Cube));
        for (const auto p : {glm::vec3(-4,1,-3), glm::vec3(3,1,2), glm::vec3(0,1,16)}) {
            auto& cube = *scene.createObject("Cubo convencional");
            cube.transform().setPosition(p);
            cube.transform().setScale(2);
            cube.addComponent<MeshRenderer>(mesh);
            auto& m = cube.addComponent<Material>(shader, glm::vec3(1), ShadingModel::BlinnPhong);
            const auto brick = assets / "textures/brick";
            m.setTexture(app.textures().load(brick / "brick_texture.png"));
            m.setNormalMap(app.textures().load(brick / "brick_normal.png", TextureColorSpace::Linear));
            m.setOcclusionMap(app.textures().load(brick / "brick_occlusion.png", TextureColorSpace::Linear));
            m.setSpecular(0.2f,32);
        }
        auto model = app.models().load(assets / "models/character/IreliaRigAnimations.fbx");
        auto& character = model->instantiate(scene, "Modelo convencional", shader);
        character.transform().setPosition({0,0,3});
        character.transform().setScale(0.01f);

        auto& sun = *scene.createObject("Sol");
        sun.transform().setRotation(glm::vec3(-55,-30,0));
        auto& directional = sun.addComponent<DirectionalLight>();
        directional.intensity = 0.9f;
        directional.ambient = 0.35f;
        directional.shadows.halfExtent = 25;
        directional.shadows.distance = 40;
        directional.shadows.farPlane = 90;
        app.addBehavior(sun, "LightController", {{"constantAmbient",1}});
        auto& point = *scene.createObject("Luz puntual");
        point.transform().setPosition({-5,4,3});
        auto& pl = point.addComponent<PointLight>();
        pl.color = {1,0.75f,0.5f}; pl.intensity = 35; pl.range = 25;
        auto& spot = *scene.createObject("Spotlight");
        spot.transform().setPosition({5,8,0});
        spot.transform().setRotation(glm::vec3(-90,0,0));
        auto& sl = spot.addComponent<SpotLight>();
        sl.intensity = 70; sl.range = 25; sl.innerAngle = 25; sl.outerAngle = 45;

        auto& camera = *scene.createObject("Camara libre");
        camera.transform().setPosition({0,18,24});
        camera.transform().setRotation(glm::vec3(-37,0,0));
        camera.addComponent<Camera>(60,0.1f,150);
        app.addBehavior(camera, "FreeCameraController", {{"speed",8}});
        app.setActiveCamera(camera.id());
    }
    const SceneRegistration registration("TerrainScene", build);
}
