#pragma once

#include <memory>
#include <string>
#include <unordered_map>

#include "graphics/Texture2D.h"

class TextureLoader {
public:
    // ==============================
    // Imágenes de color compartidas
    // ==============================
    std::shared_ptr<Texture2D> load(const std::filesystem::path& path);
private:
    // ==============================
    // Caché sin prolongar la vida de los recursos
    // ==============================
    std::unordered_map<std::string, std::weak_ptr<Texture2D>> cache_;
};
