#include <cmath>
#include <stdexcept>

#include "components/Material.h"
#include "components/MeshRenderer.h"
#include "graphics/Primitives.h"
#include "graphics/Terrain.h"
#include "graphics/TerrainSurface.h"
#include "scene/Scene.h"

namespace {
    void validateDimensions(glm::vec2 dimensions) {
        if (!std::isfinite(dimensions.x) || !std::isfinite(dimensions.y) || dimensions.x <= 0 ||
            dimensions.y <= 0)
            throw std::invalid_argument("[Terrain] Las dimensiones deben ser positivas y finitas.");
    }
}

void Terrain::setDimensions(GameObject& terrain, glm::vec2 dimensions) {
    validateDimensions(dimensions);
    terrain.transform().setScale({dimensions.x, 1, dimensions.y});
}

GameObject& Terrain::create(Scene& scene, const std::string& name, glm::vec2 dimensions, std::shared_ptr<ShaderProgram> shader, std::shared_ptr<TerrainSurface> surface, glm::vec2 tiling) {
    if (!shader || shader->variant() != ShaderVariant::Terrain || !surface)
        throw std::invalid_argument("[Terrain] Se requiere shader Terrain y TerrainSurface.");
    validateDimensions(dimensions);
    auto mesh = std::make_shared<Mesh>(Primitives::create(PrimitiveType::Plane));
    auto& object = *scene.createObject(name);
    object.transform().setScale({dimensions.x, 1, dimensions.y});
    object.addComponent<MeshRenderer>(std::move(mesh));
    auto& material = object.addComponent<Material>(std::move(shader), glm::vec3(1), ShadingModel::BlinnPhong);
    material.setTerrainSurface(std::move(surface));
    material.setTiling(tiling);
    material.setSpecular(1.0f, 32.0f); // Intensidad global; cada capa mantiene la propia.
    return object;
}

std::shared_ptr<ShaderProgram> Terrain::shader(const std::filesystem::path& assets) {
    return std::make_shared<ShaderProgram>(assets / "shaders/lit.vert", assets / "shaders/lit.frag", ShaderVariant::Terrain);
}
