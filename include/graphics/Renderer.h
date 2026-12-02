#pragma once

#include <filesystem>
#include <memory>

#include "graphics/ShaderProgram.h"
#include "graphics/ShadowMap.h"

class Scene;
class Camera;

class Renderer {
public:
    // ==============================
    // Inicialización posterior a la ventana
    // ==============================
    void initialize(const std::filesystem::path& assets);
    void render(Scene& scene, const Camera& camera, int width, int height);
private:
    // ==============================
    // Recursos de la pasada de profundidad
    // ==============================
    std::unique_ptr<ShaderProgram> depthShader_;
    ShadowMap shadowMap_;
};
