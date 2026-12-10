#pragma once

#include <array>
#include <filesystem>
#include <memory>
#include <unordered_map>

#include <glm/glm.hpp>
#include <glad/glad.h>

namespace UI {
    class Font {
    public:
        struct Glyph {
            glm::vec2 size{0}, bearing{0};
            glm::vec4 uv{0}; // izquierda, arriba, derecha, abajo
            float advance = 0;
        };
        explicit Font(const std::filesystem::path& path);
        ~Font();
        Font(const Font&) = delete;
        Font& operator=(const Font&) = delete;
        const Glyph& glyph(unsigned codepoint) const;
        GLuint texture() const { return texture_; }
        float ascender() const { return ascender_; }
        float lineHeight() const { return lineHeight_; }
        static constexpr float PixelSize = 128.0f;

    private:
        GLuint texture_ = 0;
        float ascender_ = 0, lineHeight_ = 0;
        std::array<Glyph, 256> glyphs_{};
    };

    class FontLoader {
    public:
        std::shared_ptr<Font> load(const std::filesystem::path& path);

    private:
        // Un atlas por ruta, compartido durante la vida de Application.
        std::unordered_map<std::string, std::shared_ptr<Font>> fonts_;
    };
}
