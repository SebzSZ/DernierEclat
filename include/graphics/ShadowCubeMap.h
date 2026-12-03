#pragma once

#include <array>
#include <glad/glad.h>

class ShadowCubeMap {
public:
    // ==============================
    // Gestión del recurso
    // ==============================
    ShadowCubeMap() = default;
    ~ShadowCubeMap();
    ShadowCubeMap(const ShadowCubeMap&) = delete;
    ShadowCubeMap& operator=(const ShadowCubeMap&) = delete;
    void resize(int resolution);
    // ==============================
    // Escritura y muestreo
    // ==============================
    // Caras: +X, -X, +Y, -Y, +Z, -Z. Cambia framebuffer y viewport;
    // el llamador debe preparar el estado de la siguiente pasada.
    void beginFace(unsigned int face) const;
    void bind(unsigned int unit) const;

private:
    // Seis destinos de color y un renderbuffer de profundidad compartido entre pasadas.
    std::array<GLuint, 6> framebuffers_{};
    GLuint depthBuffer_ = 0;
    GLuint texture_ = 0;
    int resolution_ = 0;
};