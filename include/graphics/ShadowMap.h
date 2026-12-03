#pragma once

#include <glad/glad.h>
#include <string>

class ShadowMap {
public:
    // ==============================
    // Mapa de profundidad redimensionable
    // ==============================
    ShadowMap() = default;
    ~ShadowMap();
    ShadowMap(const ShadowMap&) = delete;
    ShadowMap& operator=(const ShadowMap&) = delete;
    void resize(int resolution, const std::string& label = "Sombras");
    // Cambia framebuffer y viewport; el llamador prepara después la siguiente pasada.
    void begin() const;
    void bind(unsigned int unit) const;
private:
    // ==============================
    // Recursos exclusivos de la pasada de sombras
    // ==============================
    GLuint framebuffer_ = 0;
    GLuint texture_ = 0;
    int resolution_ = 0;
};
