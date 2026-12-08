#pragma once

#include <array>
#include <memory>
#include <glm/glm.hpp>
#include "graphics/Texture2D.h"

class Material;
class ShaderProgram;

// Recurso de Material: instantánea de cuatro materiales, no un componente nuevo.
// Orden: fondo, R, G, B. Crear/reemplazar solamente con contexto GL activo.
class TerrainSurface final {
public:
    TerrainSurface(const std::array<const Material*, 4>& layers,
                   std::shared_ptr<Texture2D> blendMap, unsigned resolution = 512);
    ~TerrainSurface();
    TerrainSurface(const TerrainSurface&) = delete;
    TerrainSurface& operator=(const TerrainSurface&) = delete;
    void bind(ShaderProgram& shader, unsigned blendUnit) const;

private:
    struct Layer {
        glm::vec3 color, specularColor;
        glm::vec2 tiling;
        float specular, shininess, normalStrength, heightScale, occlusionStrength, opacity;
        bool normal, height, flipNormalY;
    };
    std::array<Layer, 4> layers_{};
    // Albedo sRGB; normal, altura POM, AO, especular y opacidad lineales.
    std::array<GLuint, 6> arrays_{};
    std::shared_ptr<Texture2D> blendMap_;
    GLuint blendSampler_ = 0;
};
