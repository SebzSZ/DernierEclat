#include "core/Console.h"
#include "graphics/TextureLoader.h"

// ==============================
// Reutilización de imágenes cargadas
// ==============================
std::shared_ptr<Texture2D> TextureLoader::load(const std::filesystem::path& path) {
    const auto resolved = std::filesystem::weakly_canonical(std::filesystem::absolute(path));
    const auto key = resolved.generic_u8string();
    auto& cached = cache_[key];
    if (auto texture = cached.lock()) return texture;
    auto texture = std::make_shared<Texture2D>(resolved);
    cached = texture;
    Console::event("Texturas", "Imagen cargada: " + resolved.filename().u8string(), "+");
    return texture;
}
