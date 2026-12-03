#pragma once

#include <memory>
#include <stdexcept>
#include <utility>

#include "graphics/Texture2D.h"
#include "graphics/ShaderProgram.h"
#include "scene/Component.h"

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

private:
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