#include <algorithm>
#include <glm/gtc/matrix_transform.hpp>

#include "ui/CanvasRenderer.h"

namespace UI {
    namespace {
        // Recupera exactamente el estado que esta pasada modifica, también por excepción.
        struct State {
            GLint program, vao, buffer, active, texture, sampler, viewport[4], scissor[4];
            GLint srcRGB, dstRGB, srcAlpha, dstAlpha, equationRGB, equationAlpha, polygon[2];
            GLboolean depth, blend, cull, srgb, scissorEnabled, stencil, depthMask, colorMask[4];
            State() {
                glGetIntegerv(GL_CURRENT_PROGRAM, &program);
                glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
                glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &buffer);
                glGetIntegerv(GL_ACTIVE_TEXTURE, &active);
                glActiveTexture(GL_TEXTURE0);
                glGetIntegerv(GL_TEXTURE_BINDING_2D, &texture);
                glGetIntegeri_v(GL_SAMPLER_BINDING, 0, &sampler);
                glGetIntegerv(GL_VIEWPORT, viewport);
                glGetIntegerv(GL_SCISSOR_BOX, scissor);
                glGetIntegerv(GL_BLEND_SRC_RGB, &srcRGB);
                glGetIntegerv(GL_BLEND_DST_RGB, &dstRGB);
                glGetIntegerv(GL_BLEND_SRC_ALPHA, &srcAlpha);
                glGetIntegerv(GL_BLEND_DST_ALPHA, &dstAlpha);
                glGetIntegerv(GL_BLEND_EQUATION_RGB, &equationRGB);
                glGetIntegerv(GL_BLEND_EQUATION_ALPHA, &equationAlpha);
                glGetIntegerv(GL_POLYGON_MODE, polygon);
                depth = glIsEnabled(GL_DEPTH_TEST);
                blend = glIsEnabled(GL_BLEND);
                cull = glIsEnabled(GL_CULL_FACE);
                srgb = glIsEnabled(GL_FRAMEBUFFER_SRGB);
                scissorEnabled = glIsEnabled(GL_SCISSOR_TEST);
                stencil = glIsEnabled(GL_STENCIL_TEST);
                glGetBooleanv(GL_DEPTH_WRITEMASK, &depthMask);
                glGetBooleanv(GL_COLOR_WRITEMASK, colorMask);
            }
            static void enable(GLenum cap, GLboolean on) {
                if (on)
                    glEnable(cap);
                else
                    glDisable(cap);
            }
            ~State() {
                glUseProgram(program);
                glBindVertexArray(vao);
                glBindBuffer(GL_ARRAY_BUFFER, buffer);
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, texture);
                glBindSampler(0, sampler);
                glActiveTexture(active);
                glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
                glScissor(scissor[0], scissor[1], scissor[2], scissor[3]);
                glBlendFuncSeparate(srcRGB, dstRGB, srcAlpha, dstAlpha);
                glBlendEquationSeparate(equationRGB, equationAlpha);
                glPolygonMode(GL_FRONT_AND_BACK, polygon[0]);
                glDepthMask(depthMask);
                glColorMask(colorMask[0], colorMask[1], colorMask[2], colorMask[3]);
                enable(GL_DEPTH_TEST, depth);
                enable(GL_BLEND, blend);
                enable(GL_CULL_FACE, cull);
                enable(GL_FRAMEBUFFER_SRGB, srgb);
                enable(GL_SCISSOR_TEST, scissorEnabled);
                enable(GL_STENCIL_TEST, stencil);
            }
        };
        // Decodificación mínima de UTF-8; un carácter no incluido se presenta como '?'.
        unsigned nextCodepoint(const std::string& text, std::size_t& i) {
            const auto first = static_cast<unsigned char>(text[i++]);
            if (first < 128) return first;
            int count = first >= 0xC2 && first <= 0xDF ? 1
                      : first >= 0xE0 && first <= 0xEF ? 2
                      : first >= 0xF0 && first <= 0xF4 ? 3
                                                       : 0;
            if (!count) return '?';
            unsigned code = first & ((1u << (6 - count)) - 1u);
            for (int j = 0; j < count; ++j) {
                if (i == text.size() || (static_cast<unsigned char>(text[i]) & 0xC0) != 0x80) return '?';
                code = (code << 6) | (static_cast<unsigned char>(text[i++]) & 0x3F);
            }
            if ((count == 1 && code < 128) || (count == 2 && code < 2048) || (count == 3 && code < 65536) ||
                code > 0x10FFFF || (code >= 0xD800 && code <= 0xDFFF))
                return '?';
            return code;
        }
    }
    CanvasRenderer::~CanvasRenderer() {
        if (vbo_) glDeleteBuffers(1, &vbo_);
        if (vao_) glDeleteVertexArrays(1, &vao_);
        if (sampler_) glDeleteSamplers(1, &sampler_);
    }
    void CanvasRenderer::initialize(const std::filesystem::path& assets) {
        State state;
        imageShader_ = std::make_unique<ShaderProgram>(assets / "shaders/canvas_image.vert", assets / "shaders/canvas_image.frag");
        textShader_ = std::make_unique<ShaderProgram>(assets / "shaders/canvas_text.vert", assets / "shaders/canvas_text.frag");
        glGenVertexArrays(1, &vao_);
        glGenBuffers(1, &vbo_);
        glGenSamplers(1, &sampler_);
        glBindVertexArray(vao_);
        glBindBuffer(GL_ARRAY_BUFFER, vbo_);
        glBufferData(GL_ARRAY_BUFFER, 24 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
        glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
        glEnableVertexAttribArray(0);
        glSamplerParameteri(sampler_, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glSamplerParameteri(sampler_, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glSamplerParameteri(sampler_, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glSamplerParameteri(sampler_, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    void CanvasRenderer::quad(glm::vec2 p, glm::vec2 s, glm::vec4 uv) {
        const float x = p.x, y = p.y, r = x + s.x, b = y + s.y;
        const float vertices[] = {x, y, uv.x, uv.y, x, b, uv.x, uv.w, r, y, uv.z, uv.y,
                                  r, y, uv.z, uv.y, x, b, uv.x, uv.w, r, b, uv.z, uv.w};
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glDrawArrays(GL_TRIANGLES, 0, 6);
    }
    void CanvasRenderer::render(const Canvas& canvas, int width, int height) {
        if (width <= 0 || height <= 0 || canvas.elements().empty()) return;
        State state;
        const auto view = Viewport::fit(width, height);
        glViewport(view.x, view.y, view.width, view.height);
        glScissor(view.x, view.y, view.width, view.height);
        glEnable(GL_SCISSOR_TEST);
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glDisable(GL_CULL_FACE);
        glDisable(GL_STENCIL_TEST);
        glEnable(GL_BLEND);
        glEnable(GL_FRAMEBUFFER_SRGB);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glBlendEquation(GL_FUNC_ADD);
        glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        glBindVertexArray(vao_);
        glBindBuffer(GL_ARRAY_BUFFER, vbo_);
        glBindSampler(0, sampler_);
        const auto projection = glm::ortho(0.0f, Canvas::Width, Canvas::Height, 0.0f);
        ordered_.clear();
        for (const auto& item : canvas.elements())
            if (item->visible) ordered_.push_back(item.get());
        std::stable_sort(ordered_.begin(), ordered_.end(), [](const Element* a, const Element* b) { return a->order < b->order; });
        for (const auto* element : ordered_) {
            auto& shader = element->kind == Element::Kind::Image ? *imageShader_ : *textShader_;
            shader.use();
            shader.setMatrix4("uProjection", projection);
            shader.setVector3("uColor", glm::vec3(element->color));
            shader.setFloat("uAlpha", element->color.a);
            shader.setInt("uTexture", 0);
            if (element->kind == Element::Kind::Image) {
                const auto& item = static_cast<const Image&>(*element);
                if (!item.texture || item.size.x <= 0 || item.size.y <= 0) continue;
                item.texture->bind(0);
                quad(item.position, item.size, {0, 1, 1, 0}); // Texture2D invierte filas al cargar
            } else {
                const auto& item = static_cast<const Text&>(*element);
                if (!item.font || item.size <= 0) continue;
                glBindTexture(GL_TEXTURE_2D, item.font->texture());
                const float scale = item.size / Font::PixelSize;
                float x = item.position.x, baseline = item.position.y + item.font->ascender() * scale;
                for (std::size_t i = 0; i < item.content.size();) {
                    const auto c = nextCodepoint(item.content, i);
                    if (c == '\r') continue;
                    if (c == '\n') {
                        x = item.position.x;
                        baseline += item.font->lineHeight() * scale;
                        continue;
                    }
                    const auto& glyph = item.font->glyph(c);
                    if (glyph.size.x > 0 && glyph.size.y > 0)
                        quad({x + glyph.bearing.x * scale, baseline - glyph.bearing.y * scale},
                             glyph.size * scale, glyph.uv);
                    x += glyph.advance * scale;
                }
            }
        }
    }
}
