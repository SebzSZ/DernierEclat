#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <glm/glm.hpp>

class Scene;
class GameObject;
class ShaderProgram;
class TerrainSurface;

namespace Terrain {
    // Plano XZ centrado, Y=0; dimensiones finales antes del Transform padre.
    GameObject& create(Scene& scene, const std::string& name, glm::vec2 dimensions, std::shared_ptr<ShaderProgram> shader, std::shared_ptr<TerrainSurface> surface, glm::vec2 tiling = glm::vec2(1));
    void setDimensions(GameObject& terrain, glm::vec2 dimensions);
    std::shared_ptr<ShaderProgram> shader(const std::filesystem::path& assets);
}
