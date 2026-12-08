#pragma once

#include <memory>
#include <stdexcept>
#include <utility>

#include "graphics/Texture2D.h"
#include "graphics/ShaderProgram.h"
#include "scene/Component.h"

class TerrainSurface;

enum class AlphaMode { Opaque, Mask, Blend };

enum class ShadingModel { Unlit, BlinnPhong };

class Material final : public Component {
public:
    // El shader se proporciona explícitamente. ShadingModel selecciona los parámetros
    // que envía Renderer; no carga ni sustituye shaders.
    explicit Material(std::shared_ptr<ShaderProgram> shader, glm::vec3 color = glm::vec3(1.0f), ShadingModel shading = ShadingModel::Unlit)
        : shader_(std::move(shader)), color_(std::move(color)), shading_(shading) {
        if (!shader_)
            throw std::invalid_argument("[Material] Se requiere un shader.");
    }

    // ==============================
    // Apariencia del objeto
    // ==============================
    // Color sRGB, convertido a lineal por los shaders del proyecto.
    void setColor(const glm::vec3& color) { color_ = color; }
    const glm::vec3& color() const { return color_; }
    ShaderProgram& shader() const { return *shader_; }

    // ==============================
    // Textura e iluminación del material
    // ==============================
    ShadingModel shading() const { return shading_; }
    void setTexture(std::shared_ptr<Texture2D> texture) { texture_ = std::move(texture); }
    const std::shared_ptr<Texture2D>& texture() const { return texture_; }
    void setTiling(glm::vec2 value) { tiling_ = value; }
    glm::vec2 tiling() const { return tiling_; }
    void setSpecular(float strength, float shininess) {
        specular_ = strength;
        shininess_ = shininess;
    }
    float specular() const { return specular_; }
    float shininess() const { return shininess_; }

    void setNormalMap(std::shared_ptr<Texture2D> value) { normal_=std::move(value); }
    void setHeightMap(std::shared_ptr<Texture2D> value) { height_=std::move(value); }
    void setOcclusionMap(std::shared_ptr<Texture2D> value) { occlusion_=std::move(value); }
    void setSpecularMap(std::shared_ptr<Texture2D> value) { specularMap_=std::move(value); }
    void setOpacityMap(std::shared_ptr<Texture2D> value) { opacityMap_ = std::move(value); }
    const auto& normalMap() const { return normal_; }
    const auto& heightMap() const { return height_; }
    const auto& occlusionMap() const { return occlusion_; }
    const auto& specularMap() const { return specularMap_; }
    const auto& opacityMap() const { return opacityMap_; }
    void setSpecularColor(glm::vec3 value) { specularColor_=value; }
    glm::vec3 specularColor() const { return specularColor_; }
    void setNormalStrength(float value) { normalStrength_ = value; }
    void setHeightScale(float value) { heightScale_ = value; }
    void setOcclusionStrength(float value) { occlusionStrength_ = value; }
    void setFlipNormalY(bool value) { flipNormalY_=value; }
    float normalStrength() const { return normalStrength_; }
    float heightScale() const { return heightScale_; }
    float occlusionStrength() const { return occlusionStrength_; }
    bool flipNormalY() const { return flipNormalY_; }

    // Opaque ignora opacidad. Mask recorta opacity * albedo.a * opacityMap.r
    // con UV originales, también en sombras. Blend combina esas fuentes sin
    // recorte y no proyecta sombras. Cada mapa ausente aporta 1.
    // Puede reemplazar la heurística del importador sin cambiar las texturas.
    void setAlphaMode(AlphaMode mode) { alphaMode_ = mode; }
    AlphaMode alphaMode() const { return alphaMode_; }
    void setAlphaCutoff(float value) { alphaCutoff_ = value; }
    float alphaCutoff() const { return alphaCutoff_; }
    void setOpacity(float value) { opacity_ = value; }
    float opacity() const { return opacity_; }

    void setTerrainSurface(std::shared_ptr<TerrainSurface> value) { terrain_ = std::move(value); }
    const auto& terrainSurface() const { return terrain_; }

private:
    std::shared_ptr<TerrainSurface> terrain_;
    AlphaMode alphaMode_ = AlphaMode::Opaque;
    float alphaCutoff_ = 0.5f;
    float opacity_ = 1.0f;
    std::shared_ptr<Texture2D> normal_,height_,occlusion_,specularMap_,opacityMap_;
    glm::vec3 specularColor_{1};
    float normalStrength_=1, heightScale_=0.04f, occlusionStrength_=1;
    bool flipNormalY_=false;

    // ==============================
    // Estado interno
    // ==============================
    // Shader y textura pueden compartirse entre materiales; sus últimos propietarios los liberan.
    std::shared_ptr<ShaderProgram> shader_;
    glm::vec3 color_;
    ShadingModel shading_;
    std::shared_ptr<Texture2D> texture_;
    glm::vec2 tiling_{1.0f};
    float specular_ = 0.3f;
    float shininess_ = 32.0f;
};
