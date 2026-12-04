#pragma once

#include <memory>
#include <cmath>
#include <stdexcept>
#include <utility>

#include "graphics/Texture2D.h"
#include "graphics/ShaderProgram.h"
#include "scene/Component.h"

enum class AlphaMode { Opaque, Mask };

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
        if (strength < 0.0f || shininess < 1.0f)
            throw std::invalid_argument("[Material] Specular >= 0 y shininess >= 1.");
        specular_ = strength;
        shininess_ = shininess;
    }
    float specular() const { return specular_; }
    float shininess() const { return shininess_; }

    void setNormalMap(std::shared_ptr<Texture2D> value) { normal_=std::move(value); }
    void setHeightMap(std::shared_ptr<Texture2D> value) { height_=std::move(value); }
    void setOcclusionMap(std::shared_ptr<Texture2D> value) { occlusion_=std::move(value); }
    void setSpecularMap(std::shared_ptr<Texture2D> value) { specularMap_=std::move(value); }
    const auto& normalMap() const { return normal_; }
    const auto& heightMap() const { return height_; }
    const auto& occlusionMap() const { return occlusion_; }
    const auto& specularMap() const { return specularMap_; }
    void setSpecularColor(glm::vec3 value) { specularColor_=value; }
    glm::vec3 specularColor() const { return specularColor_; }
    void setNormalStrength(float value) { validate(value); normalStrength_=value; }
    void setHeightScale(float value) { validate(value); heightScale_=value; }
    void setOcclusionStrength(float value) {
        validate(value);
        if (value>1) throw std::invalid_argument("[Material] Oclusion debe estar entre 0 y 1.");
        occlusionStrength_=value;
    }
    void setFlipNormalY(bool value) { flipNormalY_=value; }
    float normalStrength() const { return normalStrength_; }
    float heightScale() const { return heightScale_; }
    float occlusionStrength() const { return occlusionStrength_; }
    bool flipNormalY() const { return flipNormalY_; }

    void setAlphaMode(AlphaMode mode) { alphaMode_ = mode; }
    AlphaMode alphaMode() const { return alphaMode_; }
    void setAlphaCutoff(float value) {
        if (!std::isfinite(value) || value<0 || value>1)
            throw std::invalid_argument("[Material] Alpha cutoff debe estar entre 0 y 1.");
        alphaCutoff_ = value;
    }
    float alphaCutoff() const { return alphaCutoff_; }
private:
    AlphaMode alphaMode_ = AlphaMode::Opaque;
    float alphaCutoff_ = 0.5f;
    static void validate(float v) {
        if (!std::isfinite(v) || v<0) throw std::invalid_argument("[Material] Valor no negativo y finito requerido.");
    }
    std::shared_ptr<Texture2D> normal_,height_,occlusion_,specularMap_;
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