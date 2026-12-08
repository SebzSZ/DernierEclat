#pragma once

#include <array>
#include <filesystem>
#include <memory>

#include "graphics/CollisionDebugRenderer.h"
#include "graphics/LightingSettings.h"
#include "graphics/Mesh.h"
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
    void render(Scene& scene, const Camera& camera, int width, int height, int x = 0, int y = 0);
    LightingSettings& lightingSettings() { return lighting_; }
    void toggleCollisionDebug() { collisionDebug_.setEnabled(!collisionDebug_.isEnabled()); }
    bool collisionDebugEnabled() const { return collisionDebug_.isEnabled(); }

private:
    // ==============================
    // Configuración y recursos de sombras
    // ==============================
    void renderSkybox(const Scene& scene, const glm::mat4& view, const glm::mat4& projection);
    std::unique_ptr<ShaderProgram> skyboxShader_;
    std::unique_ptr<Mesh> skyboxMesh_;
    CollisionDebugRenderer collisionDebug_;
    LightingSettings lighting_;
    std::unique_ptr<ShaderProgram> depthShader_;
    std::unique_ptr<ShaderProgram> pointDepthShader_;
    std::unique_ptr<ShaderProgram> terrainDepthShader_, terrainPointDepthShader_;
    std::array<ShadowMap, LightingSettings::MaxDirectionalLights> directionalMaps_;
    std::array<ShadowMap, LightingSettings::MaxSpotLights> spotMaps_;
    std::array<ShadowCubeMap, LightingSettings::MaxPointLights> pointMaps_;
    GLuint dummyDepth2D_ = 0;
    GLuint dummyDepthCube_ = 0;
};
