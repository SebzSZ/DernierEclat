#pragma once

#include "ui/Canvas.h"
#include "graphics/ShaderProgram.h"

namespace UI {
    class CanvasRenderer {
    public:
        CanvasRenderer() = default;
        ~CanvasRenderer();
        CanvasRenderer(const CanvasRenderer&) = delete;
        CanvasRenderer& operator=(const CanvasRenderer&) = delete;
        void initialize(const std::filesystem::path& assets);
        void render(const Canvas& canvas, int framebufferWidth, int framebufferHeight);

    private:
        void quad(glm::vec2 position, glm::vec2 size, glm::vec4 uv);
        GLuint vao_ = 0, vbo_ = 0, sampler_ = 0;
        std::unique_ptr<ShaderProgram> imageShader_, textShader_;
        std::vector<const Element*> ordered_;
    };
}
