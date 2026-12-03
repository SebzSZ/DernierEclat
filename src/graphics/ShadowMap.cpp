#include <algorithm>
#include <stdexcept>

#include "core/Console.h"
#include "graphics/ShadowMap.h"

// El propietario debe mantener activo el contexto hasta liberar estos recursos.
ShadowMap::~ShadowMap() {
    if (framebuffer_) glDeleteFramebuffers(1, &framebuffer_);
    if (texture_) glDeleteTextures(1, &texture_);
}

void ShadowMap::resize(int resolution, const std::string& label) {
    if (resolution == resolution_) return;
    GLint maximum = 0, viewport[2]{};
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maximum);
    glGetIntegerv(GL_MAX_VIEWPORT_DIMS, viewport);
    const int limit = std::min(maximum, std::min(viewport[0], viewport[1]));
    if (resolution < 1 || resolution > limit)
        throw std::invalid_argument("[ShadowMap] Resolucion fuera del limite GPU: " + std::to_string(limit));

    // Prepara y valida el reemplazo antes de liberar el mapa anterior.
    GLuint texture = 0, framebuffer = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, resolution, resolution,
                 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    // El shader realiza las comparaciones de PCF sobre muestras de profundidad sin interpolar.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    // La profundidad máxima del borde evita añadir oclusores fuera del mapa.
    const float border[] = {1, 1, 1, 1};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);
    glGenFramebuffers(1, &framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, texture, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    const bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
    if (!complete) {
        glDeleteFramebuffers(1, &framebuffer);
        glDeleteTextures(1, &texture);
        throw std::runtime_error("[ShadowMap] Framebuffer incompleto; prueba una resolucion menor.");
    }
    if (framebuffer_) glDeleteFramebuffers(1, &framebuffer_);
    if (texture_) glDeleteTextures(1, &texture_);
    framebuffer_ = framebuffer;
    texture_ = texture;
    resolution_ = resolution;
    Console::event(label, "Mapa GPU preparado: " + std::to_string(resolution_) + " x " + std::to_string(resolution_) + " px");
}

// ==============================
// Escritura y lectura del mapa
// ==============================
void ShadowMap::begin() const {
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_);
    glViewport(0, 0, resolution_, resolution_);
    glClearDepth(1.0);
    glClear(GL_DEPTH_BUFFER_BIT);
}
void ShadowMap::bind(unsigned int unit) const {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, texture_);
}
