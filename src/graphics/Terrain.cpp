#include "graphics/Terrain.h"
#include "graphics/TerrainSurface.h"
#include "graphics/Primitives.h"
#include "core/Application.h"
#include "components/Material.h"
#include "components/MeshRenderer.h"
#include <cmath>
#include <stdexcept>

void Terrain::setDimensions(GameObject& terrain, glm::vec2 dimensions) {
    if (!std::isfinite(dimensions.x) || !std::isfinite(dimensions.y) ||
        dimensions.x <= 0 || dimensions.y <= 0)
        throw std::invalid_argument("[Terrain] Las dimensiones deben ser positivas y finitas.");
    terrain.transform().setScale({dimensions.x, 1, dimensions.y});
}

GameObject& Terrain::create(Scene& scene, const std::string& name, glm::vec2 dimensions,
                           std::shared_ptr<ShaderProgram> shader,
                           std::shared_ptr<TerrainSurface> surface, glm::vec2 tiling) {
    if (!shader || shader->variant() != ShaderVariant::Terrain || !surface)
        throw std::invalid_argument("[Terrain] Se requiere shader Terrain y TerrainSurface.");
    if (!std::isfinite(dimensions.x) || !std::isfinite(dimensions.y) ||
        dimensions.x <= 0 || dimensions.y <= 0)
        throw std::invalid_argument("[Terrain] Las dimensiones deben ser positivas y finitas.");
    auto mesh = std::make_shared<Mesh>(Primitives::create(PrimitiveType::Plane));
    auto& object = *scene.createObject(name);
    setDimensions(object, dimensions);
    object.addComponent<MeshRenderer>(std::move(mesh));
    auto& material = object.addComponent<Material>(std::move(shader), glm::vec3(1), ShadingModel::BlinnPhong);
    material.setTerrainSurface(std::move(surface));
    material.setTiling(tiling);
    material.setSpecular(1.0f, 32.0f); // Intensidad global; cada capa mantiene la propia.
    return object;
}

std::shared_ptr<ShaderProgram> Terrain::shader(const std::filesystem::path& assets) {
    return std::make_shared<ShaderProgram>(assets / "shaders/lit.vert", assets / "shaders/lit.frag",
                                            ShaderVariant::Terrain);
}

std::shared_ptr<TerrainSurface> Terrain::provisionalSurface(Application& app,
    const std::filesystem::path& assets, bool details) {
    auto program = shader(assets);
    Material background(program), red(program), green(program), blue(program);
    const auto root = assets / "textures/terrain";
    const auto load = [&](const auto& file, TextureColorSpace space) {
        auto result = app.textures().load(file, space);
        if (result->isMissing()) throw std::runtime_error("[Terrain demo] Falta recurso: " + file.u8string());
        return result;
    };
    const std::array<Material*, 4> layers = {&background, &red, &green, &blue};
    const char* colors[] = {"camino4.png", "camino2.png", "camino3.png", "camino1.png"};
    for (unsigned i = 0; i < layers.size(); ++i) {
        layers[i]->setTexture(load(root / colors[i], TextureColorSpace::sRGB));
        layers[i]->setSpecular(0.08f, 24.0f);
    }
    if (details) {
        const auto brick = assets / "textures/brick";
        // R prueba normal + AO + especular; G prueba normal sin AO.
        red.setNormalMap(load(brick / "brick_normal.png", TextureColorSpace::Linear));
        red.setOcclusionMap(load(brick / "brick_occlusion.png", TextureColorSpace::Linear));
        red.setSpecularMap(load(brick / "brick_specular.png", TextureColorSpace::Linear));
        red.setSpecular(0.5f, 64.0f);
        green.setNormalMap(red.normalMap());
        green.setNormalStrength(0.55f);
        // Fondo y B no tienen mapas adicionales. POM permanece opcional, apagado en la demo.
    }
    return std::make_shared<TerrainSurface>(
        std::array<const Material*,4>{&background, &red, &green, &blue},
        load(root / "blendmap-p4.png", TextureColorSpace::Linear));
}
