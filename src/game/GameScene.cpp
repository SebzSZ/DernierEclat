#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <limits>
#include <memory>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

#include <glm/gtc/matrix_transform.hpp>

#include "components/Animator.h"
#include "components/AudioSource.h"
#include "components/Camera.h"
#include "components/Collider.h"
#include "components/DirectionalLight.h"
#include "components/Material.h"
#include "components/MeshRenderer.h"
#include "components/PointLight.h"
#include "core/Application.h"
#include "game/GameAssets.h"
#include "game/GameHud.h"
#include "game/LabyrinthConfig.h"
#include "game/LabyrinthData.h"
#include "graphics/Primitives.h"
#include "graphics/Terrain.h"
#include "graphics/TerrainSurface.h"
#include "scene/SceneRegistry.h"

// Vínculos con los scripts de jugabilidad.
void attachPlayerController(GameObject&, Input&, GameHud&, Animator*, float, float, std::size_t, std::size_t, GameObject::ID);
void attachFollowCamera(GameObject&, Input&, GameObject::ID, GameObject::ID);
void attachEnemyController(GameObject&, Application&, GameHud&, GameObject::ID, Animator*, GameObject::ID);
GameObject::ID createPlayerFlashlight(Application&, GameObject::ID, GameObject::ID, GameObject::ID);
void attachGraphicsSettings(GameObject&, Application&, const std::filesystem::path&);
void attachGameProgress(GameObject&, Application&, GameHud&, GameObject::ID, std::array<GameObject::ID, 4>, std::array<GameObject::ID, 4>, GameObject::ID, GameObject::ID);
void attachShadowFollow(GameObject& object, GameObject::ID target);
void attachChestLights(GameObject&, std::array<GameObject::ID, 8>);

namespace {
    namespace Data = LabyrinthData;
    namespace Config = LabyrinthConfig;
    using Path = std::filesystem::path;
    using ID = GameObject::ID;
    using ModelPtr = std::shared_ptr<const Model>;

    // Recursos compartidos durante la construcción. Las instancias retienen sus mallas y materiales.
    class SceneBuilder {
    public:
        SceneBuilder(Application& app, const Path& assets)
            : app(app), scene(app.scene()), assets(assets),
              shader(
                  std::make_shared<ShaderProgram>(assets / "shaders/lit.vert", assets / "shaders/lit.frag")),
              cube(std::make_shared<Mesh>(Primitives::create(PrimitiveType::Cube))),
              sphere(std::make_shared<Mesh>(Primitives::create(PrimitiveType::Sphere, 16, 12))) {}

        // Creación de objetos y primitivas de respaldo.
        GameObject& shape(const std::string& name, glm::vec3 position, glm::vec3 size, glm::vec3 color,
                          bool round = false, GameObject* parent = nullptr) {
            auto* obj = scene.createObject(name);
            obj->setParent(parent);
            obj->transform().setPosition(position);
            obj->transform().setScale(size);
            obj->addComponent<MeshRenderer>(round ? sphere : cube);
            obj->addComponent<Material>(shader, color, ShadingModel::BlinnPhong);
            return *obj;
        }

        GameObject& group(const std::string& name, glm::vec3 position = glm::vec3(0)) {
            auto* obj = scene.createObject(name);
            obj->transform().setPosition(position);
            return *obj;
        }

        // Búsqueda y caché de modelos FBX.
        ModelPtr model(const std::string& name) {
            auto found = models.find(name);
            if (found != models.end())
                return found->second;
            ModelPtr result;
            if (Config::UseModels && !name.empty()) {
                Path path = assets / "models" / name;
                if (!std::filesystem::exists(path)) {
                    path = assets / name;
                    if (!std::filesystem::exists(path) && std::filesystem::exists(assets / "models")) {
                        Path match;
                        for (const auto& entry :
                             std::filesystem::recursive_directory_iterator(assets / "models")) {
                            if (entry.is_regular_file() && entry.path().filename() == Path(name).filename()) {
                                if (!match.empty()) {
                                    match.clear();
                                    break;
                                }
                                match = entry.path();
                            }
                        }
                        if (!match.empty())
                            path = match;
                    }
                }
                if (std::filesystem::exists(path)) {
                    try {
                        result = app.models().load(path);
                    } catch (const std::exception& e) {
                        std::cerr << "[Labyrinth] " << e.what() << '\n';
                    }
                } else
                    std::cerr << "[Labyrinth] Modelo ausente: " << name << '\n';
            }
            models.emplace(name, result);
            return result;
        }

        // Referencias de malla y calibración de las transformaciones importadas.
        struct MeshReference {
            bool valid = false;
            std::string name;
            glm::mat4 global{1};
            glm::vec3 min{0}, max{0};
        };

        MeshReference reference(const Model& m, const std::string& meshName) {
            std::vector<glm::mat4> globals;
            std::vector<std::size_t> candidates;
            for (std::size_t i = 0; i < m.nodes().size(); ++i) {
                const auto& n = m.nodes()[i];
                globals.push_back(n.parent < 0 ? n.local : globals[n.parent] * n.local);
                if (!n.meshes.empty())
                    candidates.push_back(i);
            }
            auto found = std::find_if(candidates.begin(), candidates.end(),
                                      [&](std::size_t i) { return m.nodes()[i].name == meshName; });
            if (found == candidates.end()) {
                if (candidates.size() != 1)
                    return {};
                found = candidates.begin();
            }
            const auto& n = m.nodes()[*found];
            MeshReference ref;
            ref.name = n.name;
            ref.global = globals[*found];
            ref.min = glm::vec3(std::numeric_limits<float>::max());
            ref.max = -ref.min;
            for (auto index : n.meshes) {
                const auto& b = m.meshReferenceBounds(*found, index).box;
                ref.min = glm::min(ref.min, b.min);
                ref.max = glm::max(ref.max, b.max);
            }
            ref.valid = std::abs(glm::determinant(ref.global)) > 1e-12f;
            return ref;
        }

        glm::mat4 fit(const MeshReference& ref, glm::vec3 center, glm::vec3 dimensions) {
            const auto size = ref.max - ref.min;
            std::array<int, 3> perm{0, 1, 2}, best = perm;
            float error = std::numeric_limits<float>::max();
            // El FBX puede contener otra escala/unidad y una permutación de ejes.
            do {
                glm::vec3 ratios;
                for (int i = 0; i < 3; ++i)
                    ratios[i] = dimensions[i] / std::max(size[perm[i]], 1e-8f);
                const glm::vec3 l(std::log(ratios.x), std::log(ratios.y), std::log(ratios.z));
                float mean = (l.x + l.y + l.z) / 3;
                float candidate = glm::dot(l - glm::vec3(mean), l - glm::vec3(mean));
                if (candidate + 1e-5f < error) {
                    error = candidate;
                    best = perm;
                }
            } while (std::next_permutation(perm.begin(), perm.end()));
            glm::mat4 result(0.0f);
            result[3][3] = 1;
            for (int i = 0; i < 3; ++i)
                result[best[i]][i] = dimensions[i] / std::max(size[best[i]], 1e-8f) *
                                     ((i == 0 && Config::MirrorMeshX) ? -1.0f : 1.0f);
            result[3] = glm::vec4(center - glm::vec3(result * glm::vec4((ref.min + ref.max) * 0.5f, 0)), 1);
            return result;
        }

        // Instanciación de elementos visuales del escenario.
        bool visual(const std::string& file, const std::string& mesh, const glm::mat4& world,
                    GameObject* parent, const Data::Wall* fitTo = nullptr) {
            auto m = model(file);
            if (!m)
                return false;
            const auto ref = reference(*m, mesh);
            if (!ref.valid)
                return false;
            auto correction = fitTo ? fit(ref, fitTo->localCenter, fitTo->localSize) : meshCorrection;
            auto& root = m->instantiate(scene, mesh, shader);
            if (parent)
                root.setParent(parent);
            auto matrix = world * correction * glm::inverse(ref.global);
            if (parent)
                matrix = glm::inverse(parent->transform().worldMatrix()) * matrix;
            root.transform().setLocalMatrix(matrix);
            // Cada fila del export representa una malla, no una nueva copia de todo el prefab.
            std::vector<GameObject*> stack{&root};
            while (!stack.empty()) {
                auto* obj = stack.back();
                stack.pop_back();
                if (auto* renderer = obj->getComponent<MeshRenderer>()) {
                    if (!obj->parent() || obj->parent()->name() != ref.name)
                        renderer->setEnabled(false);
                }
                for (auto* child : obj->children())
                    stack.push_back(child);
            }
            return true;
        }

        void wallCalibration() {
            auto m = model("Wall.fbx");
            if (!m)
                return;
            const auto ref = reference(*m, "Wall");
            if (!ref.valid)
                return;
            meshCorrection = fit(ref, Data::WallVisuals[0].localCenter, Data::WallVisuals[0].localSize);
            meshCorrection[3] = glm::vec4(0, 0, 0, 1);
        }

        // Modelos de personajes y animaciones.
        Animator* character(GameObject& parent, const char* path, float scale, float yaw, unsigned idle,
                            unsigned walk, glm::vec3 color) {
            if (auto m = model(path)) {
                auto& root = m->instantiate(scene, parent.name() + " Model", shader);
                root.setParent(parent);
                root.transform().setScale(scale);
                root.transform().setRotation(glm::vec3(0, yaw, 0));
                auto* animator = root.getComponent<Animator>();
                if (animator && idle < animator->clips().size() && walk < animator->clips().size())
                    return animator;
                if (animator)
                    std::cerr << "[Labyrinth] Revisar indices de clips de " << parent.name() << '\n';
                return nullptr;
            }
            shape(parent.name() + " Body", {0, 0.8f, 0}, {0.65f, 1.6f, 0.65f}, color, false, &parent);
            return nullptr;
        }

        // Recursos compartidos por el constructor de escena.
        Application& app;
        Scene& scene;
        Path assets;
        std::shared_ptr<ShaderProgram> shader;
        std::shared_ptr<Mesh> cube, sphere;
        std::unordered_map<std::string, ModelPtr> models;
        glm::mat4 meshCorrection = glm::scale(glm::mat4(1), glm::vec3(-0.01f, 0.01f, 0.01f));
    };

    // Construcción de la escena de juego.
    void build(Application& app, const Path& assets) {
        SceneBuilder b(app, assets);
        auto& scene = b.scene;

        auto& fog = scene.fogSettings();
        fog.enabled = true;
        fog.color = {0.28f, 0.31f, 0.34f};
        fog.density = 0.035f / Config::WorldScale;
        fog.gradient = 1.5f;
        fog.skyDistance = 120.0f * Config::WorldScale;

        // Cielo y ambientación.
        auto& skybox =
            scene.setSkybox({assets / "textures/skybox/right.png", assets / "textures/skybox/left.png",
                             assets / "textures/skybox/top.png", assets / "textures/skybox/bottom.png",
                             assets / "textures/skybox/front.png", assets / "textures/skybox/back.png"});

        skybox.rotation = {0.0f, 0.0f, 0.0f};
        skybox.color = {1.0f, 1.0f, 1.0f};
        skybox.intensity = 1.0f;

        // Calibración inicial de las mallas de pared.
        b.wallCalibration();
        // El suelo no participa en colisiones; el movimiento se mantiene en XZ.
        auto terrainShader = Terrain::shader(assets);
        const auto terrainPath = assets / "textures" / "terrain";
        const auto configureTerrainLayer = [&](Material& material, const Path& albedo, const Path& normal,
                                               const Path& height, const Path& ao, float tiling) {
            material.setTexture(app.textures().load(albedo));
            material.setNormalMap(app.textures().load(normal, TextureColorSpace::Linear));
            material.setHeightMap(app.textures().load(height, TextureColorSpace::Linear));
            material.setOcclusionMap(app.textures().load(ao, TextureColorSpace::Linear));
            material.setTiling({tiling, tiling});
            material.setNormalStrength(1.0f);
            material.setHeightScale(0.02f);
            material.setOcclusionStrength(0.5f);
            material.setSpecular(0.12f, 16.0f);
        };

        Material cobblestone(terrainShader, glm::vec3(1.0f), ShadingModel::BlinnPhong);
        Material dirt(terrainShader, glm::vec3(1.0f), ShadingModel::BlinnPhong);
        Material moss(terrainShader, glm::vec3(1.0f), ShadingModel::BlinnPhong);
        Material gravel(terrainShader, glm::vec3(1.0f), ShadingModel::BlinnPhong);

        configureTerrainLayer(cobblestone, 
                              terrainPath / "Cobblestone03_2K_BaseColor.png",
                              terrainPath / "Cobblestone03_2K_Normal.png",
                              terrainPath / "Cobblestone03_2K_Height.png",
                              terrainPath / "Cobblestone03_2K_AO.png", 18.0f);
        configureTerrainLayer(dirt,
                              terrainPath / "Dirt02_2K_BaseColor.png",
                              terrainPath / "Dirt02_2K_Normal.png",
                              terrainPath / "Dirt02_2K_Height.png",
                              terrainPath / "Dirt02_2K_AO.png", 20.0f);
        configureTerrainLayer(moss,
                              terrainPath / "Moss01_2K_BaseColor.png",
                              terrainPath / "Moss01_2K_Normal.png",
                              terrainPath / "Moss01_2K_Height.png",
                              terrainPath / "Moss01_2K_AO.png", 24.0f);
        configureTerrainLayer(gravel,
                              terrainPath / "Gravel01_2K_BaseColor.png",
                              terrainPath / "Gravel01_2K_Normal.png",
                              terrainPath / "Gravel01_2K_Height.png",
                              terrainPath / "Gravel01_2K_AO.png", 28.0f);

        auto blendMap = app.textures().load(terrainPath / "BlendMap.png", TextureColorSpace::Linear);
        auto terrainSurface = std::make_shared<TerrainSurface>(
            std::array<const Material*, 4>{&cobblestone, &dirt, &moss, &gravel}, blendMap, 512);
        Terrain::create(scene, "Ground", {40.0f, 40.0f}, terrainShader, terrainSurface);

        // Paredes visuales del laberinto.
        auto& walls = b.group("Walls");
        int number = 0;
        for (const auto& w : Data::WallVisuals) {
            if (!b.visual("Wall.fbx", "Wall", w.world, &walls, &w))
                b.shape("Wall " + std::to_string(++number), w.center, w.half * 2.0f, {0.45f, 0.44f, 0.39f},
                        false, &walls);
        }

        // Volúmenes de colisión de las paredes.
        auto& solids = b.group("Wall Colliders");
        for (const auto& w : Data::Walls) {
            auto* obj = scene.createObject("Wall Collider");
            obj->setParent(solids);
            obj->transform().setPosition((w.min + w.max) * 0.5f);
            obj->addComponent<Collider>(ColliderType::AABB).setManualAABB({0, 0, 0}, (w.max - w.min) * 0.5f);
        }

        // Arco de entrada y bloqueo de la salida.
        const auto& arch = Data::Arch;
        if (!b.visual("Wall_ArchRound.fbx", "Wall_ArchRound", arch.world, &walls, &arch)) {
            b.shape("Arch L", arch.center + glm::vec3(-arch.half.x + 0.2f, -0.1f, 0),
                    {0.4f, arch.half.y * 2, 0.4f}, {0.45f, 0.44f, 0.39f});
            b.shape("Arch R", arch.center + glm::vec3(arch.half.x - 0.2f, -0.1f, 0),
                    {0.4f, arch.half.y * 2, 0.4f}, {0.45f, 0.44f, 0.39f});
            b.shape("Arch lintel", arch.center + glm::vec3(0, arch.half.y - 0.3f, 0),
                    {arch.half.x * 2, 0.6f, 0.4f}, {0.45f, 0.44f, 0.39f});
        }
        auto& entrance = b.group("Entrance Obstacles");
        auto* gate = scene.createObject("Exit blocker");
        gate->setParent(entrance);
        gate->transform().setPosition({arch.center.x, 0.9f, arch.center.z});
        gate->addComponent<Collider>(ColliderType::AABB).setManualAABB({0, 0, 0}, {arch.half.x, 0.9f, 0.16f});

        // Decoraciones y referencias a los objetos interactivos.
        auto& decorations = b.group("Decorations");
        std::array<ID, 4> chests{};
        std::array<ID, 8> chestLights{};
        std::array<ID, 4> fakes{};
        std::array<GameObject*, 4> chestRoots{};
        std::array<GameObject*, 4> fakeRoots{};
        std::array<bool, 4> chestVisual{};
        std::array<bool, 4> fakeVisual{};

        // Cofres reales: triggers e iluminación dorada.
        for (std::size_t i = 0; i < chests.size(); ++i) {
            auto& c = b.group("Chest " + std::to_string(i + 1), Data::Chests[i]);
            auto& trigger = c.addComponent<Collider>(ColliderType::SBB);
            trigger.setManualSBB({0, 0.55f, 0}, 0.85f);
            trigger.setTrigger(true);
            chests[i] = c.id();
            chestRoots[i] = &c;

            auto* glow = scene.createObject("Chest Light");
            glow->setParent(c);
            glow->transform().setPosition({0, 1.0f, 0});
            auto& gold = glow->addComponent<PointLight>();
            gold.color = {1.0f, 0.65f, 0.12f};
            gold.intensity = 6.0f * Config::WorldScale * Config::WorldScale;
            gold.range = 3.0f * Config::WorldScale;
            gold.shadows.enabled = false;
            gold.setEnabled(false);
            chestLights[i] = glow->id();
        }

        // Señuelos: triggers e iluminación anaranjada.
        for (std::size_t i = 0; i < fakes.size(); ++i) {
            auto& f = b.group("Fake " + std::to_string(i + 1), Data::Fakes[i]);
            auto& trigger = f.addComponent<Collider>(ColliderType::SBB);
            trigger.setManualSBB({0, 0.3f, 0}, 0.8f);
            trigger.setTrigger(true);
            fakes[i] = f.id();
            fakeRoots[i] = &f;

            auto* glow = scene.createObject("Fake Light");
            glow->setParent(f);
            glow->transform().setPosition({0, 1.0f, 0});

            auto& gold = glow->addComponent<PointLight>();

            gold.color = {1.0f, 0.40f, 0.12f};
            gold.intensity = 6.0f * Config::WorldScale * Config::WorldScale;
            gold.range = 3.0f * Config::WorldScale;

            gold.shadows.enabled = false;
            gold.setEnabled(false);

            chestLights[chests.size() + i] = glow->id();
        }

        // Modelos de decoración, cofres y señuelos importados desde Unity.
        for (const auto& p : Data::Props) {
            GameObject* parent = &decorations;
            if (p.chest >= 0)
                parent = chestRoots[p.chest];
            else if (p.fake >= 0)
                parent = fakeRoots[p.fake];
            else if (std::string(p.group) == "EntranceObstacles")
                parent = &entrance;
            bool drawn = b.visual(p.file, p.mesh, p.world, parent);
            if (p.chest >= 0)
                chestVisual[p.chest] = chestVisual[p.chest] || drawn;
            else if (p.fake >= 0)
                fakeVisual[p.fake] = fakeVisual[p.fake] || drawn;
        }

        // Representaciones alternativas si no se encuentra el modelo.
        for (std::size_t i = 0; i < chests.size(); ++i)
            if (!chestVisual[i])
                b.shape("Chest Visual", {0, 0.35f, 0}, {0.7f, 0.7f, 0.6f}, {0.8f, 0.57f, 0.15f}, false,
                        chestRoots[i]);
        for (std::size_t i = 0; i < fakes.size(); ++i)
            if (!fakeVisual[i])
                b.shape("Fake Visual", {0, 0.25f, 0}, {0.45f, 0.45f, 0.45f}, {0.7f, 0.7f, 0.6f}, true,
                        fakeRoots[i]);
        b.shape("Closed exit", {arch.center.x, 0.9f, arch.center.z}, {arch.half.x * 2, 1.8f, 0.32f},
                {0.4f, 0.25f, 0.1f}, false, &entrance);

        // Trigger de victoria.
        auto& exit = b.group("Exit Trigger", Data::Exit);
        auto& exitTrigger = exit.addComponent<Collider>(ColliderType::AABB);
        exitTrigger.setManualAABB({0, 0, 0}, {1.1f, 1.0f, 0.4f});
        exitTrigger.setTrigger(true);

        // Jugador: posición inicial, collider y modelo.
        auto& player = b.group("Player", Data::PlayerSpawn);
        player.addComponent<Collider>(ColliderType::OBB, GeometryScope::Subtree);
        auto& playerHitSound = player.addComponent<AudioSource>();
        playerHitSound.clip = app.audio().load(assets / GameAssets::PlayerHitSound);
        playerHitSound.global = true;
        auto* playerAnimator =
            b.character(player, Config::PlayerModel, Config::PlayerModelScale, Config::PlayerModelYaw,
                        Config::PlayerIdle, Config::PlayerWalk, {0.3f, 0.6f, 0.9f});

        // HUD y gestión del progreso.
        auto& hud = b.group("HUD").addComponent<GameHud>(app, assets);
        auto& manager = b.group("Game Manager");
        auto& objectSound = manager.addComponent<AudioSource>();
        objectSound.clip = app.audio().load(assets / GameAssets::ObjectOpenSound);
        objectSound.global = true;
        auto& gameMusic = scene.createObject("Game Music")->addComponent<AudioSource>();
        gameMusic.clip = app.audio().load(assets / GameAssets::GameMusic);
        gameMusic.global = true;
        gameMusic.looping = true;
        gameMusic.play();
        attachGameProgress(manager, app, hud, player.id(), chests, fakes, entrance.id(), exit.id());

        // Enemigo: aparición aleatoria en los puntos de patrulla.
        static std::mt19937 generator{std::random_device{}()};

        std::uniform_int_distribution<std::size_t> distribution(0, Data::Patrol.size() - 1);

        const std::size_t spawnIndex = distribution(generator);

        auto& enemy = b.group("Enemy", Data::Nodes[Data::Patrol[spawnIndex]]);
        auto& collider = enemy.addComponent<Collider>(ColliderType::OBB, GeometryScope::Subtree);
        collider.setManualOBB({0.0f, 0.0f, 0.0f}, {0.35f, 0.8f, 0.35f});
        auto* enemyAnimator =
            b.character(enemy, Config::EnemyModel, Config::EnemyModelScale, Config::EnemyModelYaw,
                        Config::EnemyStun, Config::EnemyCooldown, {0.7f, 0.17f, 0.13f});
        auto& enemyFoundSound = enemy.addComponent<AudioSource>();
        enemyFoundSound.clip = app.audio().load(assets / GameAssets::EnemyFoundSound);
        enemyFoundSound.global = true;
        enemyFoundSound.volume = 0.7f;

        // Escala global: agrupa los objetos del mundo antes de crear cámara y luces.
        auto& world = b.group("World");
        world.transform().setScale(Config::WorldScale);
        for (const auto& item : scene.objects()) {
            auto* obj = item.get();
            if (obj != &world && obj != &hud.object() && obj != &manager && !obj->parent() &&
                !obj->isPendingDestroy())
                obj->setParent(world);
        }

        // Cámara en tercera persona y controladores del jugador.
        auto& camera = b.group("Camera");
        camera.addComponent<Camera>(65, 0.08f * Config::WorldScale, 120.0f * Config::WorldScale);
        attachPlayerController(player, app.input(), hud, playerAnimator, Config::WalkSpeed, Config::RunSpeed,
                               Config::PlayerIdle, Config::PlayerWalk, camera.id());
        attachChestLights(player, chestLights);
        attachFollowCamera(camera, app.input(), player.id(), gate->id());
        app.setActiveCamera(camera.id());

        // Linterna y controlador del enemigo.
        const auto flashlight = createPlayerFlashlight(app, player.id(), camera.id(), enemy.id());

        attachEnemyController(enemy, app, hud, player.id(), enemyAnimator, flashlight);

        // Iluminación direccional y sombras centradas en el jugador.
        auto& sun = b.group("Sun");
        sun.transform().setRotation(glm::vec3(-55, -30, 0));
        auto& light = sun.addComponent<DirectionalLight>();
        light.intensity = Config::SunIntensity;
        light.ambient = Config::SunAmbient;
        light.shadows.center = player.transform().worldPosition();

        light.shadows.halfExtent = 8.0f * Config::WorldScale;

        light.shadows.distance = 45.0f * Config::WorldScale;

        light.shadows.nearPlane = 0.1f * Config::WorldScale;

        light.shadows.farPlane = 100.0f * Config::WorldScale;

        light.shadows.minimumBias = 0.005f * Config::WorldScale;

        light.shadows.snapToTexels = true;

        attachShadowFollow(sun, player.id());

        app.lightingSettings().resolution = Config::ShadowResolution;

        // Panel de configuración gráfica.
        auto* settings = scene.createObject("Graphics Settings");
        attachGraphicsSettings(*settings, app, assets / "fonts/DejaVuSans.ttf");
    }

    // Registro de la escena.
    const SceneRegistration registration("GameScene", build);
}
