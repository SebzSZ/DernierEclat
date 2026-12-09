#pragma once

#include <memory>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "graphics/Texture2D.h"
#include "ui/Font.h"

namespace UI {
    struct Element {
        enum class Kind { Image, Text };
        explicit Element(Kind value) : kind(value) {}
        virtual ~Element() = default;
        const Kind kind;
        glm::vec2 position{0.0f}; // esquina superior izquierda
        glm::vec4 color{1.0f};
        bool visible = true;
        int order = 0;
    };
    struct Image final : Element {
        Image() : Element(Kind::Image) {}
        std::shared_ptr<Texture2D> texture;
        glm::vec2 size{100.0f};
    };
    struct Text final : Element {
        Text() : Element(Kind::Text) {}
        std::string content;
        std::shared_ptr<Font> font;
        float size = 32.0f;
    };
    class Canvas {
    public:
        static constexpr float Width = 1920.0f, Height = 1080.0f;
        Image& createImage();
        Text& createText();
        // Referencias estables hasta clear() o destrucción de la escena.
        void clear() { elements_.clear(); }
        const std::vector<std::unique_ptr<Element>>& elements() const { return elements_; }

    private:
        std::vector<std::unique_ptr<Element>> elements_;
    };
    struct Viewport {
        int x, y, width, height;
        static Viewport fit(int width, int height);
    };
}
