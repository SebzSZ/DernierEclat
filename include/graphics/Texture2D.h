#pragma once

#include <cstddef>
#include <filesystem>
#include <glad/glad.h>
#include <stdexcept>

// El espacio describe los datos de entrada: sRGB se decodifica al muestrear; Linear no.
enum class TextureColorSpace { sRGB, Linear };

class Texture2D {
public:
    // ==============================
    // Carga de una imagen de color
    // ==============================
    explicit Texture2D(const std::filesystem::path& path, TextureColorSpace colorSpace = TextureColorSpace::sRGB);
    Texture2D(const unsigned char* encoded, std::size_t size, TextureColorSpace space);
    Texture2D(unsigned width, unsigned height, const unsigned char* rgba, TextureColorSpace space);
    bool hasTransparency() const { return hasTransparency_; }
    bool isMissing() const { return missing_; }
    ~Texture2D();
    Texture2D(const Texture2D&) = delete;
    Texture2D& operator=(const Texture2D&) = delete;
    void bind(unsigned int unit) const;

    class LoadError final : public std::runtime_error {
    public:
        using std::runtime_error::runtime_error;
    };
    
private:
    friend class TextureLoader;
    void decode(const unsigned char* bytes, std::size_t size, TextureColorSpace space);
    void upload(unsigned width, unsigned height, const unsigned char* rgba, TextureColorSpace space);
    bool missing_ = false;
    GLuint texture_ = 0;
    bool hasTransparency_ = false;
};
