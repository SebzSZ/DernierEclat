#pragma once

#include <filesystem>
#include <glad/glad.h>

class Texture2D {
public:
    // ==============================
    // Carga de una imagen de color
    // ==============================
    explicit Texture2D(const std::filesystem::path& path);
    ~Texture2D();
    Texture2D(const Texture2D&) = delete;
    Texture2D& operator=(const Texture2D&) = delete;
    void bind(unsigned int unit) const;
private:
    // ==============================
    // Recurso de OpenGL
    // ==============================
    GLuint texture_ = 0;
};
