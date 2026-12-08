#include <algorithm>
#include <iomanip>
#include <sstream>
#include "components/AudioSource.h"
#include "components/Camera.h"
#include "components/DirectionalLight.h"
#include "components/Material.h"
#include "components/MeshRenderer.h"
#include "core/Application.h"
#include "game/ScreenUI.h"
#include "graphics/Primitives.h"
#include "scene/SceneRegistry.h"

namespace {
class AudioControls final : public Component {
public:
    AudioControls(Application& app, GameObject::ID global, GameObject::ID spatial,
                  GameObject::ID parent, GameObject::ID camera, UI::Text& status)
        : app_(app), global_(global), spatial_(spatial), parent_(parent), camera_(camera), status_(status) {}
private:
    void onUpdate(float) override {
        auto& input=app_.input();
        auto& scene=object().scene();
        auto* global=scene.find(global_)->getComponent<AudioSource>();
        auto* spatialObject=scene.find(spatial_);
        auto* spatial=spatialObject?spatialObject->getComponent<AudioSource>():nullptr;
        if (input.isKeyPressed(GLFW_KEY_F1)) global->play();
        if (input.isKeyPressed(GLFW_KEY_F2)) global->stop();
        if (input.isKeyPressed(GLFW_KEY_UP)) volume_=std::min(1.0f,volume_+0.1f);
        if (input.isKeyPressed(GLFW_KEY_DOWN)) volume_=std::max(0.0f,volume_-0.1f);
        global->volume=volume_;
        if (spatial) {
            if (input.isKeyPressed(GLFW_KEY_F3)) spatial->play();
            if (input.isKeyPressed(GLFW_KEY_F4)) spatial->stop();
            if (input.isKeyPressed(GLFW_KEY_LEFT)) spatial->range=std::max(0.0f,spatial->range-2);
            if (input.isKeyPressed(GLFW_KEY_RIGHT)) spatial->range+=2;
            if (input.isKeyPressed(GLFW_KEY_F5)) spatial->setEnabled(!spatial->isEnabled());
            if (input.isKeyPressed(GLFW_KEY_F6)) {
                auto* parent=scene.find(parent_);
                parent->setActive(!parent->isActive());
            }
            spatial->volume=volume_;
        }
        std::ostringstream status;
        status<<std::fixed<<std::setprecision(1)<<"Volumen: "<<volume_
              <<"    Global: "<<(global->isPlaying()?"reproduciendo":"detenido");
        if (spatial) {
            const auto* camera=scene.find(camera_);
            status<<"\nEspacial: "<<(spatial->isPlaying()?"reproduciendo":"detenido")
                  <<"    Distancia: "<<glm::length(spatialObject->transform().worldPosition()-camera->transform().worldPosition())
                  <<"    Rango: "<<spatial->range
                  <<"\nComponente: "<<(spatial->isEnabled()?"activo":"inactivo")
                  <<"    Jerarquía: "<<(spatialObject->isActiveInHierarchy()?"activa":"inactiva");
        } else status<<"\nFuente espacial destruida. R reconstruye AudioScene.";
        status_.content=status.str();
        // La destrucción se aplica al finalizar Scene::update, sin usar después el puntero.
        if (spatialObject && input.isKeyPressed(GLFW_KEY_F7)) scene.destroyObject(spatialObject);
        if (input.isKeyPressed(GLFW_KEY_R)) app_.restartScene();
        if (input.isKeyPressed(GLFW_KEY_TAB)) app_.changeScene("MainMenuScene");
    }
    Application& app_;
    GameObject::ID global_, spatial_, parent_, camera_;
    UI::Text& status_;
    float volume_=0.6f;
};

void build(Application& app, const std::filesystem::path& assets) {
    auto& scene=app.scene();
    auto shader=std::make_shared<ShaderProgram>(assets/"shaders/lit.vert",assets/"shaders/lit.frag");
    auto sphere=std::make_shared<Mesh>(Primitives::create(PrimitiveType::Sphere));
    auto* floor=scene.createObject("Suelo");
    floor->transform().setScale({50,1,50});
    floor->addComponent<MeshRenderer>(std::make_shared<Mesh>(Primitives::create(PrimitiveType::Plane)));
    floor->addComponent<Material>(shader,glm::vec3(0.18f,0.22f,0.26f),ShadingModel::BlinnPhong);
    auto* parent=scene.createObject("Padre de fuente espacial");
    parent->transform().setPosition({0,0,-4});
    auto* spatial=scene.createObject("Fuente espacial naranja");
    spatial->setParent(*parent);
    spatial->transform().setPosition({0,1,0});
    spatial->addComponent<MeshRenderer>(sphere);
    spatial->addComponent<Material>(shader,glm::vec3(1.0f,0.4f,0.12f),ShadingModel::BlinnPhong);
    auto& source=spatial->addComponent<AudioSource>();
    source.clip=app.audio().load(assets/"audio/spatial_mono.wav");
    source.volume=0.6f; source.range=16;
    auto* global=scene.createObject("Fuente global azul");
    global->transform().setPosition({-4,1,-4});
    global->addComponent<MeshRenderer>(sphere);
    global->addComponent<Material>(shader,glm::vec3(0.1f,0.45f,1.0f),ShadingModel::BlinnPhong);
    auto& globalSource=global->addComponent<AudioSource>();
    globalSource.clip=app.audio().load(assets/"audio/global_stereo.wav");
    globalSource.volume=0.6f; globalSource.global=true;
    auto* camera=scene.createObject("Cámara oyente");
    camera->transform().setPosition({0,1.5f,4});
    camera->addComponent<Camera>(60,0.1f,150);
    app.addBehavior(*camera,"FreeCameraController",{{"speed",4},{"boost",2}});
    app.setActiveCamera(camera->id());
    auto* light=scene.createObject("Luz");
    light->transform().setRotation(glm::vec3(-60,-25,0));
    auto& sun=light->addComponent<DirectionalLight>();
    sun.ambient=0.35f; sun.intensity=0.8f; sun.shadows.enabled=false;
    ScreenUI::text(app,assets,"AudioScene - OpenAL",{50,30},42);
    auto& status=ScreenUI::text(app,assets,"",{50,100},26);
    ScreenUI::text(app,assets,
        u8"WASD: mover cámara | botón derecho + ratón: orientar | SHIFT: acelerar\n"
        u8"F1/F2: global reproducir/detener | F3/F4: espacial reproducir/detener\n"
        u8"Arriba/abajo: volumen de ambas | izquierda/derecha: rango espacial\n"
        u8"F5: activar componente | F6: activar padre | F7: destruir fuente espacial\n"
        u8"R: reiniciar prueba | TAB: menú | ESC: salir | tonos de 24 s, sin bucle",
        {50,865},25);
    scene.createObject("Controles AudioScene")->addComponent<AudioControls>(
        app,global->id(),spatial->id(),parent->id(),camera->id(),status);
}
const SceneRegistration registration("AudioScene",build);
}
