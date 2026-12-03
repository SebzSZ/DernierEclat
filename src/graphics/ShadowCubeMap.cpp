#include <algorithm>
#include <stdexcept>

#include "core/Console.h"
#include "graphics/ShadowCubeMap.h"

// ==============================
// Reserva y liberación de recursos
// ==============================
ShadowCubeMap::~ShadowCubeMap() {
    for (GLuint& fb : framebuffers_)
        if (fb) glDeleteFramebuffers(1, &fb);
    if (depthBuffer_) glDeleteRenderbuffers(1, &depthBuffer_);
    if (texture_) glDeleteTextures(1, &texture_);
}

void ShadowCubeMap::resize(int resolution) {
    if (resolution == resolution_) return;
    GLint maximum = 0, viewport[2]{};
    glGetIntegerv(GL_MAX_CUBE_MAP_TEXTURE_SIZE, &maximum);
    glGetIntegerv(GL_MAX_VIEWPORT_DIMS, viewport);
    const int limit = std::min(maximum, std::min(viewport[0], viewport[1]));
    if (resolution < 1 || resolution > limit)
        throw std::invalid_argument("[ShadowCubeMap] Resolución fuera del límite GPU: " + std::to_string(limit));

    // Conserva los recursos anteriores hasta comprobar todos los framebuffers nuevos.
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texture);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_BASE_LEVEL, 0);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAX_LEVEL, 0);
    // El canal R32F almacena distancia radial normalizada, no profundidad proyectada.
    for (int face = 0; face < 6; ++face) {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_R32F,
                     resolution, resolution, 0, GL_RED, GL_FLOAT, nullptr);
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    // Las seis caras se dibujan secuencialmente y comparten un renderbuffer de
    // profundidad para resolver visibilidad; beginFace() lo limpia en cada pasada.
    GLuint depthBuffer = 0;
    glGenRenderbuffers(1, &depthBuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, depthBuffer);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, resolution, resolution);

    std::array<GLuint, 6> framebuffers{};
    glGenFramebuffers(6, framebuffers.data());
    bool complete = true;
    for (int face = 0; face < 6; ++face) {
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffers[face]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, texture, 0);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthBuffer);
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        glReadBuffer(GL_NONE);
        complete = complete && glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

    if (!complete) {
        glDeleteFramebuffers(6, framebuffers.data());
        glDeleteRenderbuffers(1, &depthBuffer);
        glDeleteTextures(1, &texture);
        throw std::runtime_error("[ShadowCubeMap] Reserva incompleta; reduce la resolución global.");
    }

    for (GLuint& fb : framebuffers_) {
        if (fb) glDeleteFramebuffers(1, &fb);
    }
    if (depthBuffer_) glDeleteRenderbuffers(1, &depthBuffer_);
    if (texture_) glDeleteTextures(1, &texture_);

    framebuffers_ = framebuffers;
    depthBuffer_ = depthBuffer;
    texture_ = texture;
    resolution_ = resolution;
    Console::event("Sombras puntuales", "Cubemap GPU: 6 caras de " + std::to_string(resolution_) + " px por lado");
}

// ==============================
// Escritura por cara y lectura del cubemap
// ==============================
void ShadowCubeMap::beginFace(unsigned int face) const {
    if (face >= 6) throw std::out_of_range("[ShadowCubeMap] Cara fuera del intervalo 0..5.");
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffers_[face]);
    glViewport(0, 0, resolution_, resolution_);
    // Una cara sin geometría representa distancia máxima: no añade un oclusor.
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glClearDepth(1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void ShadowCubeMap::bind(unsigned int unit) const {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texture_);
}