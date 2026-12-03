#pragma once

#include <filesystem>
#include <glad/glad.h>

// El espacio describe los datos de entrada: sRGB se decodifica al muestrear; Linear no.
enum class TextureColorSpace { sRGB, Linear };

class Texture2D {
public:
    // ==============================
    // Carga de una imagen de color
    // ==============================
    explicit Texture2D(const std::filesystem::path& path, TextureColorSpace colorSpace = TextureColorSpace::sRGB);
    ~Texture2D();
    Texture2D(const Texture2D&) = delete;
    Texture2D& operator=(const Texture2D&) = delete;
    void bind(unsigned int unit) const;
private:
    GLuint texture_ = 0;
};
