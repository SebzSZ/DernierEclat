#include <algorithm>

#include "ui/Canvas.h"

namespace UI {
    Image& Canvas::createImage() {
        auto item = std::make_unique<Image>();
        auto& result = *item;
        elements_.push_back(std::move(item));
        return result;
    }
    Text& Canvas::createText() {
        auto item = std::make_unique<Text>();
        auto& result = *item;
        elements_.push_back(std::move(item));
        return result;
    }
    Viewport Viewport::fit(int width, int height) {
        const float scale = std::min(width / Canvas::Width, height / Canvas::Height);
        const int w = static_cast<int>(Canvas::Width * scale);
        const int h = static_cast<int>(Canvas::Height * scale);
        return {(width - w) / 2, (height - h) / 2, w, h};
    }
}
