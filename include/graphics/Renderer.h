#pragma once

#include <array>
#include <filesystem>
#include <memory>

#include "graphics/LightingSettings.h"
#include "graphics/ShaderProgram.h"
#include "graphics/ShadowCubeMap.h"
#include "graphics/ShadowMap.h"

class Scene;
class Camera;

class Renderer {
public:
    // ==============================
    // Constructor y destructor
    // ==============================
    Renderer() = default;
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    ~Renderer();

    // ==============================
    // Renderizado y calidad global
    // ==============================
    // Requiere un contexto OpenGL activo y debe preceder a render().
    void initialize(const std::filesystem::path& assets);
    void render(Scene& scene, const Camera& camera, int width, int height);
    LightingSettings& lightingSettings() { return lighting_; }

private:
    // ==============================
    // Configuración y recursos de sombras
    // ==============================
    LightingSettings lighting_;
    std::unique_ptr<ShaderProgram> depthShader_;
    std::unique_ptr<ShaderProgram> pointDepthShader_;
    std::array<ShadowMap, LightingSettings::MaxDirectionalLights> directionalMaps_;
    std::array<ShadowMap, LightingSettings::MaxSpotLights> spotMaps_;
    std::array<ShadowCubeMap, LightingSettings::MaxPointLights> pointMaps_;
    GLuint dummyDepth2D_ = 0;
    GLuint dummyDepthCube_ = 0;
};
