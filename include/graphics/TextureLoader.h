#pragma once

#include <memory>
#include <string>
#include <unordered_map>

#include "graphics/Texture2D.h"

class TextureLoader {
public:
    std::shared_ptr<Texture2D> load(const std::filesystem::path& path, TextureColorSpace colorSpace = TextureColorSpace::sRGB);

private:
    // Reutiliza texturas vivas sin impedir su liberación cuando dejan de tener propietarios.
    std::unordered_map<std::string, std::weak_ptr<Texture2D>> cache_;
};
