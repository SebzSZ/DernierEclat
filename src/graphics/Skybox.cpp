#include <fstream>
#include <iterator>
#include <limits>
#include <memory>
#include <stdexcept>
#include <vector>
#include <stb_image.h>

#include "graphics/Skybox.h"

namespace {
    // No cambia la unidad activa. Preserva el estado de transferencia de imágenes.
    struct RestoreUpload {
        GLint texture, alignment, rowLength, skipRows, skipPixels, buffer;
        RestoreUpload() {
            glGetIntegerv(GL_TEXTURE_BINDING_CUBE_MAP, &texture);
            glGetIntegerv(GL_UNPACK_ALIGNMENT, &alignment);
            glGetIntegerv(GL_UNPACK_ROW_LENGTH, &rowLength);
            glGetIntegerv(GL_UNPACK_SKIP_ROWS, &skipRows);
            glGetIntegerv(GL_UNPACK_SKIP_PIXELS, &skipPixels);
            glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &buffer);
        }
        ~RestoreUpload() {
            glBindTexture(GL_TEXTURE_CUBE_MAP, static_cast<GLuint>(texture));
            glPixelStorei(GL_UNPACK_ALIGNMENT, alignment);
            glPixelStorei(GL_UNPACK_ROW_LENGTH, rowLength);
            glPixelStorei(GL_UNPACK_SKIP_ROWS, skipRows);
            glPixelStorei(GL_UNPACK_SKIP_PIXELS, skipPixels);
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER, static_cast<GLuint>(buffer));
        }
    };
}

Skybox::Skybox(const Faces& faces) {
    RestoreUpload restore;
    GLint maxSize = 0;
    glGetIntegerv(GL_MAX_CUBE_MAP_TEXTURE_SIZE, &maxSize);
    glGenTextures(1, &texture_);
    if (!texture_) throw std::runtime_error("[Skybox] No se pudo crear el cubemap.");
    try {
        glBindTexture(GL_TEXTURE_CUBE_MAP, texture_);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
        glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
        int side = 0;
        for (unsigned i = 0; i < faces.size(); ++i) {
            std::ifstream file(faces[i], std::ios::binary);
            if (!file) throw std::runtime_error("[Skybox] No se pudo abrir: " + faces[i].u8string());
            const std::vector<unsigned char> bytes{std::istreambuf_iterator<char>(file), {}};
            if (bytes.empty() || bytes.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
                throw std::runtime_error("[Skybox] Imagen vacia o demasiado grande: " + faces[i].u8string());
            int w = 0, h = 0, channels = 0;
            using Pixels = std::unique_ptr<stbi_uc, decltype(&stbi_image_free)>;
            // El motor no modifica el flip global de stb; Texture2D invierte su copia.
            // Las caras del cubemap conservan el orden original de filas.
            Pixels pixels(
                stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()), &w, &h, &channels, 4),
                stbi_image_free);
            if (!pixels || w <= 0 || w != h || w > maxSize || (i && w != side))
                throw std::runtime_error("[Skybox] Se requieren seis imagenes cuadradas del mismo tamano: " + faces[i].u8string());
            side = w;
            const GLenum face = GL_TEXTURE_CUBE_MAP_POSITIVE_X + i;
            glTexImage2D(face, 0, GL_SRGB8_ALPHA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.get());
            GLint uploaded = 0;
            glGetTexLevelParameteriv(face, 0, GL_TEXTURE_WIDTH, &uploaded);
            if (uploaded != w) throw std::runtime_error("[Skybox] Fallo al reservar memoria GPU.");
        }
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_BASE_LEVEL, 0);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAX_LEVEL, 0);
    } catch (...) {
        glDeleteTextures(1, &texture_);
        texture_ = 0;
        throw;
    }
}

Skybox::~Skybox() {
    glDeleteTextures(1, &texture_);
}

void Skybox::bind(unsigned unit) const {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texture_);
}
