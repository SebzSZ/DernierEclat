#include <iostream>
#include "graphics/TextureLoader.h"

std::shared_ptr<Texture2D> TextureLoader::load(
    const std::filesystem::path& path,
    TextureColorSpace space) {
    const auto resolved =
        std::filesystem::absolute(path).lexically_normal();
    const auto key =
        std::to_string(static_cast<int>(space)) + ":" +
        resolved.generic_u8string();

    const auto cached = cache_.find(key);
    if (cached != cache_.end()) {
        if (auto texture = cached->second.lock()) {
            return texture;
        }
    }

    std::shared_ptr<Texture2D> result;
    try {
        result = std::make_shared<Texture2D>(resolved, space);
    } catch (const Texture2D::LoadError& e) {
        std::cerr << "[Texture] " << e.what() << " -> missing.png\n";
        result = missing(space);
    }

    cache_[key] = result;
    return result;
}

std::shared_ptr<Texture2D> TextureLoader::missing(TextureColorSpace space) {
    const auto key = "fallback:" +
        std::to_string(static_cast<int>(space));

    const auto cached = cache_.find(key);
    if (cached != cache_.end()) {
        if (auto texture = cached->second.lock()) {
            return texture;
        }
    }

    std::shared_ptr<Texture2D> result;
    try {
        result = std::make_shared<Texture2D>(missingPath_, space);
    } catch (const Texture2D::LoadError&) {
        // Si falta incluso missing.png, conserva una sustitución visible.
        const unsigned char pixels[] = {
            255, 0, 255, 255,
            0, 0, 0, 255,
            0, 0, 0, 255,
            255, 0, 255, 255
        };
        result = std::make_shared<Texture2D>(2, 2, pixels, space);
        std::cerr << "[Texture] Falta missing.png; se usa un patron generado.\n";
    }

    result->missing_ = true;
    cache_[key] = result;
    return result;
}
