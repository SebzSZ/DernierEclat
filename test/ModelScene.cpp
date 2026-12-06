#include <memory>
#include <string>
#include <iostream>
#include "components/Animator.h"

#include "core/Application.h"
#include "core/Console.h"
#include "components/Camera.h"
#include "components/DirectionalLight.h"
#include "components/PointLight.h"
#include "components/SpotLight.h"
#include "components/Material.h"
#include "components/MeshRenderer.h"
#include "graphics/Primitives.h"
#include "scene/SceneRegistry.h"

namespace {
    void createModelScene(Application& app, const std::filesystem::path& assets) {
        // ==============================
        // Recursos compartidos de la escena
        // ==============================
        auto shader = std::make_shared<ShaderProgram>(assets / "shaders/lit.vert", assets / "shaders/lit.frag");
        auto unlitShader = std::make_shared<ShaderProgram>(assets / "shaders/unlit.vert", assets / "shaders/unlit.frag");
        auto cubeMesh = std::make_shared<Mesh>(Primitives::create(PrimitiveType::Cube));
        auto sphereMesh = std::make_shared<Mesh>(Primitives::create(PrimitiveType::Sphere));
        auto planeMesh = std::make_shared<Mesh>(Primitives::create(PrimitiveType::Plane));
        auto& scene = app.scene();
        app.lightingSettings().resolution = 1024;
        app.lightingSettings().filtered = true;


        // ==============================
        // Luz direccional
        // ==============================
        auto* sun = scene.createObject("Sun");
        sun->transform().setRotation(glm::vec3(-55.0f, -35.0f, 0.0f));
        sun->addComponent<DirectionalLight>();
        sun->getComponent<DirectionalLight>()->intensity = 0.75f;
        sun->getComponent<DirectionalLight>()->ambient = 0.08f;
        app.addBehavior(*sun, "LightController");

        // ==============================
        // Cámara libre
        // ==============================
        auto* camera = scene.createObject("Camera");
        camera->transform().setPosition({7.0f, 5.0f, 11.0f});
        camera->transform().setRotation(glm::vec3(-20.0f, 32.0f, 0.0f));
        camera->addComponent<Camera>(60.0f, 0.1f, 100.0f);
        app.addBehavior(*camera, "FreeCameraController");
        app.setActiveCamera(camera->id());

        // CAMBIAR: ruta, escala, orientación e índices según tu FBX.
        // El archivo debe contener al menos dos clips. Idle=0, movimiento=1 son ejemplos.
        auto model=app.models().load(assets / "models/dragon/SKM_Dragon_animations.fbx");
        for(std::size_t i=0;i<model->animations().size();++i) {
            const auto& clip=model->animations()[i];
            std::cout<<"Clip "<<i<<": "<<clip.id<<" ("<<clip.duration<<" s)\n";
        }
        auto& character=model->instantiate(scene,"Character",shader);
        character.transform().setPosition({-3,0,0});
        character.transform().setScale(0.005f);
        app.addBehavior(character,"AnimatedCharacterController",
            {{"speed",3.0f},{"idleClip",3.0f},{"moveClip",2.0f},{"yawOffset",180.0f}});

        auto* cube=scene.createObject("MaterialCube");
        cube->transform().setPosition({3,1,0});
        cube->transform().setScale(2.0f);
        cube->addComponent<MeshRenderer>(cubeMesh);
        auto& material=cube->addComponent<Material>(shader,glm::vec3(1),ShadingModel::BlinnPhong);
        // CAMBIAR: rutas genéricas; las imágenes faltantes no detienen la escena.
        const auto maps=assets / "textures/brick";
        material.setTexture(app.textures().load(maps/"brick_texture.png"));
        material.setNormalMap(app.textures().load(maps/"brick_normal.png",TextureColorSpace::Linear));
        material.setHeightMap(app.textures().load(maps/"brick_displacement.png",TextureColorSpace::Linear));
        material.setOcclusionMap(app.textures().load(maps/"brick_occlusion.png",TextureColorSpace::Linear));
        material.setSpecularMap(app.textures().load(maps/"brick_specular.png",TextureColorSpace::Linear));
        material.setNormalStrength(1.0f);
        material.setHeightScale(0.04f);
        material.setOcclusionStrength(1.0f);
        material.setSpecular(0.6f,64.0f);
        material.setFlipNormalY(false); // true para mapas con convención Y invertida.

        // ==============================
        // Modelo de Lol Irelia
        // ==============================
        auto irelia = app.models().load(assets / "models/lol_irelia/LoL_Irelia.fbx");
        auto& ireliaModel = irelia->instantiate(scene, "Irelia", shader);
        ireliaModel.transform().setPosition({0, 0, -5});
        ireliaModel.transform().setScale(0.01f);

        // ==============================
        // Modelo de Ruby
        // ==============================
        auto ruby = app.models().load(assets / "models/ruby/Ruby.fbx");
        auto& rubyModel = ruby->instantiate(scene, "Ruby", shader);
        rubyModel.transform().setPosition({2, 0, -5});
        rubyModel.transform().setScale(0.01f);

        // ==============================
        // Plano del piso
        // ==============================
        auto* plane = scene.createObject("Ground");
        plane->transform().setScale({20.0f, 1.0f, 20.0f});
        plane->addComponent<MeshRenderer>(planeMesh).setCastsShadow(false);
        auto& floorMaterial = plane->addComponent<Material>(shader, glm::vec3(1.0f), ShadingModel::BlinnPhong);

        floorMaterial.setTiling({10.0f, 10.0f});
        floorMaterial.setSpecular(0.0f, 8.0f);

        // ==============================
        // Luces puntuales en las esquinas
        // ==============================
        const char* pointNames[] = {"RedPoint", "BluePoint", "GreenPoint", "YellowPoint"};
        const glm::vec3 pointPositions[] = {
            {-8.5f, 1.5f, -8.5f},
            { 8.5f, 1.5f, -8.5f},
            {-8.5f, 1.5f,  8.5f},
            { 8.5f, 1.5f,  8.5f}
        };
        const glm::vec3 pointColors[] = {
            {1.0f, 0.0f, 0.0f},
            {0.0f, 0.0f, 1.0f},
            {0.0f, 1.0f, 0.0f},
            {1.0f, 1.0f, 0.0f}
        };

        for (int i = 0; i < 4; ++i) {
            auto* pointObject = scene.createObject(pointNames[i]);
            pointObject->transform().setPosition(pointPositions[i]);
            auto& point = pointObject->addComponent<PointLight>();
            point.color = pointColors[i];
            point.intensity = 250.0f;
            point.range = 50.0f;

            auto* marker = scene.createObject(std::string(pointNames[i]) + "Marker");
            marker->setParent(pointObject);
            marker->transform().setScale(glm::vec3(0.35f));
            marker->addComponent<MeshRenderer>(sphereMesh).setCastsShadow(false);
            marker->addComponent<Material>(unlitShader, pointColors[i], ShadingModel::Unlit);
        }

        // ==============================
        // Spotlight morada desde el centro
        // ==============================
        auto* spotObject = scene.createObject("CenterSpotlight");
        spotObject->transform().setPosition({0.0f, 8.0f, 0.0f});
        spotObject->transform().setRotation(glm::vec3(-90.0f, 0.0f, 0.0f));
        auto& spot = spotObject->addComponent<SpotLight>();
        spot.color = {0.6f, 0.1f, 1.0f};
        spot.intensity = 80.0f;
        spot.range = 25.0f;
        spot.innerAngle = 55.0f;
        spot.outerAngle = 65.0f;
    }

    // Registrar la escena
    const SceneRegistration registration("ModelScene", createModelScene);
}