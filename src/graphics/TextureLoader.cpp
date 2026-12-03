#include "core/Console.h"
#include "graphics/TextureLoader.h"

// Reutiliza recursos vivos; una entrada caducada se carga de nuevo.
std::shared_ptr<Texture2D> TextureLoader::load(const std::filesystem::path& path, TextureColorSpace colorSpace) {
    // La clave incluye ruta normalizada y espacio de color: una misma imagen
    // puede requerir recursos distintos para interpretación sRGB y lineal.
    const auto resolved = std::filesystem::weakly_canonical(std::filesystem::absolute(path));
    const std::string prefix = (colorSpace == TextureColorSpace::sRGB) ? "srgb:" : "linear:";
    const auto key = prefix + resolved.generic_u8string();
    auto& cached = cache_[key];
    if (auto texture = cached.lock()) return texture;
    auto texture = std::make_shared<Texture2D>(resolved, colorSpace);
    cached = texture;
    Console::event("Texturas", "Imagen cargada: " + resolved.filename().u8string(), "+");
    return texture;
}
